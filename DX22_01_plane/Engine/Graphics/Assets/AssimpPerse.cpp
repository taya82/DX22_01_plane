//インクルード=================================================
#include "AssimpPerse.h"

#include <cassert>
#include <utility>

#include "AssetLoader.h"
#include "Engine/System/Debug/Logger.h"

#pragma comment(lib, "assimp-vc143-mtd.lib")

namespace Graphics
{
    namespace Assets
    {
        /// <summary>
        /// モデルデータの読み込み
        /// </summary>
        /// <param name="filename">読み込むモデルファイルのパス</param>
        /// <param name="texturedirectory">テクスチャファイルのディレクトリパス</param>
        /// <param name="flip">座標系を左手系に変換するかどうか</param>
        /// <returns>読み込み成功したかどうか</returns>
        bool AssimpParser::LoadModel(const std::string& filename, const std::string& texturedirectory, bool flip)
        {
            // 再読み込み用にクリア
            m_vertices.clear();
            m_indices.clear();
            m_nodes.clear();
            m_subsets.clear();
            m_materials.clear();
            m_textures.clear();
            m_bones.clear();
            m_boneIndexMap.clear();
            m_rootNodeIndex = INVALID_NODE_INDEX;

            Assimp::Importer importer;

            unsigned int flags = aiProcess_Triangulate | aiProcess_PopulateArmatureData | aiProcess_GenSmoothNormals;

            // 左手系変換フラグの追加
            if (flip)
            {
                flags |= aiProcess_ConvertToLeftHanded;
            }

            const aiScene* pScene = importer.ReadFile(filename.c_str(), flags);
            if (pScene == nullptr)
            {
                System::Debug::Logger::Log("load error", filename.c_str(), importer.GetErrorString());
                return false;
            }

            // マテリアル情報取得
            ParseMaterialData(pScene, texturedirectory, filename);

            // -------------------------------------------------------
            // 全メッシュのボーン名を先に収集し、インデックスを割り当てる
            // -------------------------------------------------------
            for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
            {
                const aiMesh* mesh = pScene->mMeshes[m];
                for (unsigned int b = 0; b < mesh->mNumBones; b++)
                {
                    const std::string boneName = mesh->mBones[b]->mName.C_Str();
                    if (m_boneIndexMap.find(boneName) == m_boneIndexMap.end())
                    {
                        int newIdx               = static_cast<int>(m_boneIndexMap.size());
                        m_boneIndexMap[boneName] = newIdx;
                    }
                }
            }

            // -------------------------------------------------------
            // メッシュデータの構築
            // -------------------------------------------------------
            m_vertices.resize(pScene->mNumMeshes);
            m_indices.resize(pScene->mNumMeshes);

            for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
            {
                const aiMesh* mesh = pScene->mMeshes[m];

                // 頂点データ自体はノード変換を焼き込まず、
                // DCCツール上のメッシュローカル空間のまま保持する。
                const std::string meshname = mesh->mName.C_Str();

                m_vertices[m].reserve(mesh->mNumVertices);
                m_indices[m].reserve(mesh->mNumFaces * 3);

                // 頂点データの取得
                for (unsigned int vidx = 0; vidx < mesh->mNumVertices; vidx++)
                {
                    Vertex v {};
                    v.meshName = meshname;

                    // ノード変換はModelNode側へ保存するため、頂点へは適用しない。
                    v.pos = mesh->mVertices[vidx];

                    v.materialIndex = mesh->mMaterialIndex;
                    v.materialName  = m_materials[mesh->mMaterialIndex].materialName;

                    // 法線もメッシュローカル空間のまま保持する。
                    v.normal = mesh->HasNormals() ? mesh->mNormals[vidx] : aiVector3D(0, 0, 0);

                    v.color    = mesh->HasVertexColors(0) ? mesh->mColors[0][vidx] : aiColor4D(1, 1, 1, 1);
                    v.texCoord = mesh->HasTextureCoords(0) ? mesh->mTextureCoords[0][vidx] : aiVector3D(0, 0, 0);
                    m_vertices[m].emplace_back(v);
                }

                // ボーン情報を解析して頂点へ紐づけ
                ParseBoneData(mesh);
                for (unsigned int b = 0; b < mesh->mNumBones; b++)
                {
                    const aiBone* bone         = mesh->mBones[b];
                    const std::string boneName = bone->mName.C_Str();
                    int boneIdx                = m_boneIndexMap[boneName];

                    for (unsigned int w = 0; w < bone->mNumWeights; w++)
                    {
                        unsigned int vertIdx = bone->mWeights[w].mVertexId;
                        float weight         = bone->mWeights[w].mWeight;

                        Vertex& v = m_vertices[m][vertIdx];
                        if (v.boneCount < 4)
                        {
                            v.boneIndex[v.boneCount]  = boneIdx;
                            v.boneWeight[v.boneCount] = weight;
                            v.boneCount++;
                        }
                        // 4本を超えるボーンは無視
                    }
                }

                // インデックスデータの取得
                for (unsigned int fidx = 0; fidx < mesh->mNumFaces; fidx++)
                {
                    aiFace face = mesh->mFaces[fidx];
                    assert(face.mNumIndices == 3);
                    for (unsigned int i = 0; i < face.mNumIndices; i++)
                    {
                        m_indices[m].emplace_back(face.mIndices[i]);
                    }
                }
            }

            // -------------------------------------------------------
            // 結合後の頂点・インデックスバッファにおける各メッシュのベース位置を計算
            // -------------------------------------------------------
            std::vector<unsigned int> vertexBases(pScene->mNumMeshes, 0);
            std::vector<unsigned int> indexBases(pScene->mNumMeshes, 0);

            unsigned int currentVertexBase = 0;
            unsigned int currentIndexBase  = 0;

            for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
            {
                vertexBases[m] = currentVertexBase;
                indexBases[m]  = currentIndexBase;

                currentVertexBase += static_cast<unsigned int>(m_vertices[m].size());
                currentIndexBase += static_cast<unsigned int>(m_indices[m].size());
            }

            // -------------------------------------------------------
            // ノード階層と、各ノードが参照するサブセット情報を取得
            // -------------------------------------------------------
            m_subsets.reserve(pScene->mNumMeshes);
            std::vector<bool> referencedMeshes(pScene->mNumMeshes, false);

            if (pScene->mRootNode != nullptr)
            {
                m_rootNodeIndex = CollectNodeHierarchy(pScene, pScene->mRootNode, INVALID_NODE_INDEX, vertexBases, indexBases, referencedMeshes);
            }

            // 通常はすべてのメッシュがノードから参照されるが、
            // 未参照メッシュが存在する場合はノード変換を適用しないサブセットとして保持する。
            for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
            {
                if (referencedMeshes[m])
                {
                    continue;
                }

                const aiMesh* mesh = pScene->mMeshes[m];

                Subset subset {};
                subset.meshName         = mesh->mName.length > 0 ? std::string(mesh->mName.C_Str()) : std::string("UnnamedMesh");
                subset.materialName     = m_materials[mesh->mMaterialIndex].materialName;
                subset.nodeIndex        = INVALID_NODE_INDEX;
                subset.useNodeTransform = false;
                subset.materialIndex    = static_cast<int>(mesh->mMaterialIndex);
                subset.vertexBase       = vertexBases[m];
                subset.vertexNum        = static_cast<unsigned int>(m_vertices[m].size());
                subset.indexBase        = indexBases[m];
                subset.indexNum         = static_cast<unsigned int>(m_indices[m].size());

                m_subsets.emplace_back(std::move(subset));
            }

            return true;
        }

        /// <summary>
        /// ノード階層を走査し、ノード情報とノードが参照するサブセット情報を生成する
        /// </summary>
        /// <param name="pScene">読み込んだシーン</param>
        /// <param name="node">現在のノード</param>
        /// <param name="parentIndex">親ノードのインデックス</param>
        /// <param name="vertexBases">メッシュごとの頂点バッファのベース位置</param>
        /// <param name="indexBases">メッシュごとのインデックスバッファのベース位置</param>
        /// <param name="outReferencedMeshes">ノードから参照されたメッシュかどうか</param>
        /// <returns>登録したノードのインデックス</returns>
        std::size_t AssimpParser::CollectNodeHierarchy(const aiScene* pScene,
                                                       const aiNode* node,
                                                       std::size_t parentIndex,
                                                       const std::vector<unsigned int>& vertexBases,
                                                       const std::vector<unsigned int>& indexBases,
                                                       std::vector<bool>& outReferencedMeshes)
        {
            if (pScene == nullptr || node == nullptr)
            {
                return INVALID_NODE_INDEX;
            }

            // aiNode::mTransformationは、親ノードから見た初期ローカル変換として保存する。
            const std::size_t nodeIndex = m_nodes.size();

            ModelNode modelNode {};
            modelNode.name                  = node->mName.length > 0 ? std::string(node->mName.C_Str()) : std::string("UnnamedNode");
            modelNode.initialLocalTransform = node->mTransformation;
            modelNode.parentIndex           = parentIndex;
            modelNode.childIndices.reserve(node->mNumChildren);

            m_nodes.emplace_back(std::move(modelNode));

            // 現在のノードが参照しているメッシュをサブセットとして登録する。
            for (unsigned int i = 0; i < node->mNumMeshes; ++i)
            {
                const unsigned int meshIndex = node->mMeshes[i];
                if (meshIndex >= pScene->mNumMeshes)
                {
                    continue;
                }

                const aiMesh* mesh = pScene->mMeshes[meshIndex];

                Subset subset {};
                subset.meshName     = mesh->mName.length > 0 ? std::string(mesh->mName.C_Str()) : std::string("UnnamedMesh");
                subset.materialName = m_materials[mesh->mMaterialIndex].materialName;
                subset.nodeIndex    = nodeIndex;

                // ボーン付きメッシュはスキニング側でノード変換を扱うため、
                // 所属ノードの変換を描画時に二重適用しない。
                subset.useNodeTransform = !mesh->HasBones();

                subset.materialIndex = static_cast<int>(mesh->mMaterialIndex);
                subset.vertexBase    = vertexBases[meshIndex];
                subset.vertexNum     = static_cast<unsigned int>(m_vertices[meshIndex].size());
                subset.indexBase     = indexBases[meshIndex];
                subset.indexNum      = static_cast<unsigned int>(m_indices[meshIndex].size());

                // 同じaiMeshが複数ノードから参照されている場合も、
                // ノードごとに別サブセットとして保持する。
                m_subsets.emplace_back(std::move(subset));
                outReferencedMeshes[meshIndex] = true;
            }

            // 子ノードを再帰的に登録し、親子関係をインデックスで保持する。
            for (unsigned int i = 0; i < node->mNumChildren; ++i)
            {
                const std::size_t childIndex =
                    CollectNodeHierarchy(pScene, node->mChildren[i], nodeIndex, vertexBases, indexBases, outReferencedMeshes);

                if (childIndex != INVALID_NODE_INDEX)
                {
                    // 再帰処理中にm_nodesが再配置される可能性があるため、
                    // ModelNodeへの参照ではなくインデックスでアクセスする。
                    m_nodes[nodeIndex].childIndices.emplace_back(childIndex);
                }
            }

            return nodeIndex;
        }

        /// <summary>
        /// マテリアル情報の取得する内部関数
        /// </summary>
        /// <param name="pScene">Assimp のシーンデータ</param>
        /// <param name="texturedirectory">テクスチャファイルのディレクトリパス</param>
        /// /// <param name="filename">読み込んだモデルファイルのパス</param>
        void AssimpParser::ParseMaterialData(const aiScene* pScene, const std::string& texturedirectory, const std::string& filename)
        {
            // 対応するテクスチャタイプ一覧
            static constexpr aiTextureType kTextureTypes[] = {
                aiTextureType_DIFFUSE,
                aiTextureType_NORMALS,
                aiTextureType_SPECULAR,
                aiTextureType_EMISSIVE,
                aiTextureType_METALNESS,
                aiTextureType_DIFFUSE_ROUGHNESS,
                aiTextureType_AMBIENT_OCCLUSION,
                aiTextureType_HEIGHT,
                aiTextureType_OPACITY,
            };

            // マテリアル数分テクスチャ・マテリアル格納エリアを用意する
            m_textures.resize(pScene->mNumMaterials);
            m_materials.reserve(pScene->mNumMaterials);

            for (unsigned int m = 0; m < pScene->mNumMaterials; m++)
            {
                aiMaterial* material = pScene->mMaterials[m];

                // マテリアル名取得
                std::string mtrlname = material->GetName().C_Str();
                System::Debug::Logger::Log(mtrlname);

                // マテリアル情報
                aiColor4D ambient(0.0f, 0.0f, 0.0f, 0.0f);
                aiColor4D diffuse(1.0f, 1.0f, 1.0f, 1.0f);
                aiColor4D specular(0.0f, 0.0f, 0.0f, 0.0f);
                aiColor4D emission(0.0f, 0.0f, 0.0f, 0.0f);
                float shininess = 0.0f;

                aiGetMaterialColor(material, AI_MATKEY_COLOR_AMBIENT, &ambient);
                aiGetMaterialColor(material, AI_MATKEY_COLOR_DIFFUSE, &diffuse);
                aiGetMaterialColor(material, AI_MATKEY_COLOR_SPECULAR, &specular);
                aiGetMaterialColor(material, AI_MATKEY_COLOR_EMISSIVE, &emission);
                aiGetMaterialFloat(material, AI_MATKEY_SHININESS, &shininess);

                // マテリアル情報を保存
                Material mtrl {};
                mtrl.materialName = mtrlname;
                mtrl.ambient      = ambient;
                mtrl.diffuse      = diffuse;
                mtrl.specular     = specular;
                mtrl.emission     = emission;
                mtrl.shininess    = shininess;

                std::vector<std::string> texpaths;

                // ディフューズテクスチャの取得
                for (unsigned int t = 0; t < material->GetTextureCount(aiTextureType_DIFFUSE); t++)
                {
                    aiString path;
                    if (AI_SUCCESS == material->Get(AI_MATKEY_TEXTURE(aiTextureType_DIFFUSE, t), path))
                    {
                        std::string texpath = path.C_Str();
                        System::Debug::Logger::Log(texpath);

                        // パス加工
                        size_t pos = texpath.find_last_of("/\\");
                        if (pos != std::string::npos)
                        {
                            texpath = texpath.substr(pos + 1);
                        }
                        texpaths.emplace_back(texpath);

                        // 内蔵テクスチャか外部ファイルかの判定
                        if (auto tex = pScene->GetEmbeddedTexture(path.C_Str()))
                        {
                            std::string uniqueKey = filename + "::" + path.C_Str();

                            auto texture = LoadTextureFromMemory(reinterpret_cast<unsigned char*>(tex->pcData), tex->mWidth, uniqueKey);
                            if (texture)
                            {
                                m_textures[m]    = texture;
                                mtrl.textureName = texpath;
                            }

                            System::Debug::Logger::Log("Embedded");
                        }
                        else
                        {
                            std::string texname = texturedirectory + "/" + texpath;
                            auto texture        = LoadTexture(texname);
                            if (texture)
                            {
                                m_textures[m]    = texture;
                                mtrl.textureName = texpath;
                            }

                            System::Debug::Logger::Log("other Embedded");
                        }
                    }
                }
                m_materials.emplace_back(mtrl);
            }
        }

        /// <summary>
        /// 指定メッシュのボーン情報の取得する内部関数
        /// </summary>
        /// <param name="mesh">Assimp のメッシュデータ</param>
        void AssimpParser::ParseBoneData(const aiMesh* mesh)
        {
            for (unsigned int b = 0; b < mesh->mNumBones; b++)
            {
                const aiBone* aiBone       = mesh->mBones[b];
                const std::string boneName = aiBone->mName.C_Str();

                // 未登録なら新規作成
                if (m_bones.find(boneName) == m_bones.end())
                {
                    BoneData bd {};
                    bd.boneName       = boneName;
                    bd.offsetMatrix   = aiBone->mOffsetMatrix;
                    m_bones[boneName] = bd;
                }

                // ウェイト情報を追記
                BoneData& bd = m_bones[boneName];
                for (unsigned int w = 0; w < aiBone->mNumWeights; w++)
                {
                    BoneWeight bw {};
                    bw.boneName    = boneName;
                    bw.vertexIndex = aiBone->mWeights[w].mVertexId;
                    bw.weight      = aiBone->mWeights[w].mWeight;
                    bd.weights.emplace_back(bw);
                }
            }
        }
    }  // namespace Assets
}  // namespace Graphics
