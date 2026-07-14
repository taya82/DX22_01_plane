//インクルード=================================================
#include "AssimpPerse.h"

#include <cassert>

#include "engine/system/debug/DebugLogger.h"

// API
#include "engine/api/TextureManagerAPI.h"

#pragma comment(lib, "assimp-vc143-mtd.lib")

namespace Utility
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
        m_subsets.clear();
        m_materials.clear();
        m_textures.clear();
        m_bones.clear();
        m_boneIndexMap.clear();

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
            System::Debug::DebugLogger::Log("load error", filename.c_str(), importer.GetErrorString());
            return false;
        }

        // マテリアル情報取得
        ParseMaterialData(pScene, texturedirectory, filename);

        // -------------------------------------------------------
        // ノード階層から各メッシュのモデル空間変換を取得
        // -------------------------------------------------------
        std::vector<aiMatrix4x4> meshTransforms(pScene->mNumMeshes);
        std::vector<std::string> meshNodeNames(pScene->mNumMeshes);
        std::vector<bool> transformAssigned(pScene->mNumMeshes, false);

        if (pScene->mRootNode != nullptr)
        {
            CollectMeshTransforms(pScene->mRootNode,
                                  aiMatrix4x4(),
                                  meshTransforms,
                                  meshNodeNames,
                                  transformAssigned);
        }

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
        m_subsets.resize(pScene->mNumMeshes);

        for (unsigned int m = 0; m < pScene->mNumMeshes; m++)
        {
            const aiMesh* mesh = pScene->mMeshes[m];

            // aiMesh::mName は、DCCツール内部のメッシュデータ名になることがある。
            // 描画パーツの識別には、メッシュを所有しているノード名を優先して使用する。
            const std::string meshname =
                !meshNodeNames[m].empty()
                    ? meshNodeNames[m]
                    : std::string(mesh->mName.C_Str());

            m_vertices[m].reserve(mesh->mNumVertices);
            m_indices[m].reserve(mesh->mNumFaces * 3);

            // ボーン付きメッシュはスキニング時にノード変換を扱うため、
            // ここでは静的メッシュにだけノード変換を焼き込む。
            const bool applyNodeTransform = !mesh->HasBones() && transformAssigned[m];
            const aiMatrix4x4& meshTransform = meshTransforms[m];

            aiMatrix3x3 normalTransform;
            if (applyNodeTransform)
            {
                normalTransform = aiMatrix3x3(meshTransform);
                normalTransform.Inverse().Transpose();
            }

            // 頂点データの取得
            for (unsigned int vidx = 0; vidx < mesh->mNumVertices; vidx++)
            {
                Vertex v {};
                v.meshName = meshname;

                v.pos = mesh->mVertices[vidx];
                if (applyNodeTransform)
                {
                    v.pos = meshTransform * v.pos;
                }

                v.materialIndex = mesh->mMaterialIndex;
                v.materialName  = m_materials[mesh->mMaterialIndex].materialName;

                v.normal = mesh->HasNormals() ? mesh->mNormals[vidx] : aiVector3D(0, 0, 0);
                if (applyNodeTransform && mesh->HasNormals())
                {
                    v.normal = normalTransform * v.normal;
                    v.normal.Normalize();
                }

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

            // サブセット情報
            m_subsets[m].indexNum      = static_cast<unsigned int>(m_indices[m].size());
            m_subsets[m].vertexNum     = static_cast<unsigned int>(m_vertices[m].size());
            m_subsets[m].meshName      = meshname;
            m_subsets[m].materialName  = m_vertices[m][0].materialName;
            m_subsets[m].materialIndex = m_vertices[m][0].materialIndex;
        }

        // サブセットのベース位置を計算
        for (int m = 0; m < static_cast<int>(m_subsets.size()); m++)
        {
            m_subsets[m].vertexBase = 0;
            m_subsets[m].indexBase  = 0;
            for (int i = m - 1; i >= 0; i--)
            {
                m_subsets[m].vertexBase += m_subsets[i].vertexNum;
                m_subsets[m].indexBase += m_subsets[i].indexNum;
            }
        }

        return true;
    }

    /// <summary>
    /// ノード階層を走査し、各メッシュのモデル空間変換を取得する
    /// </summary>
    /// <param name="node">現在のノード</param>
    /// <param name="parentTransform">親までの累積変換</param>
    /// <param name="outTransforms">メッシュごとの累積変換</param>
    /// <param name="outNodeNames">メッシュを所有するノード名</param>
    /// <param name="outAssigned">変換を取得済みかどうか</param>
    void AssimpParser::CollectMeshTransforms(const aiNode* node,
                                             const aiMatrix4x4& parentTransform,
                                             std::vector<aiMatrix4x4>& outTransforms,
                                             std::vector<std::string>& outNodeNames,
                                             std::vector<bool>& outAssigned) const
    {
        if (node == nullptr)
        {
            return;
        }

        const aiMatrix4x4 globalTransform = parentTransform * node->mTransformation;

        for (unsigned int i = 0; i < node->mNumMeshes; ++i)
        {
            const unsigned int meshIndex = node->mMeshes[i];
            if (meshIndex >= outTransforms.size())
            {
                continue;
            }

            // 現在のデータ構造では1メッシュにつき1変換のみ保持する。
            // 同じaiMeshが複数ノードから参照される場合は最初の変換を使用する。
            if (!outAssigned[meshIndex])
            {
                outTransforms[meshIndex] = globalTransform;
                outNodeNames[meshIndex]  = node->mName.C_Str();
                outAssigned[meshIndex]   = true;
            }
        }

        for (unsigned int i = 0; i < node->mNumChildren; ++i)
        {
            CollectMeshTransforms(node->mChildren[i],
                                  globalTransform,
                                  outTransforms,
                                  outNodeNames,
                                  outAssigned);
        }
    }

    /// <summary>
    /// マテリアル情報の取得する内部関数
    /// </summary>
    /// <param name="pScene">Assimp のシーンデータ</param>
    /// <param name="texturedirectory">テクスチャファイルのディレクトリパス</param>
    /// /// <param name="filename">読み込んだモデルファイルのパス</param>
    void AssimpParser::ParseMaterialData(const aiScene* pScene,
                                         const std::string& texturedirectory,
                                         const std::string& filename)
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
            System::Debug::DebugLogger::Log(mtrlname);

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
                    System::Debug::DebugLogger::Log(texpath);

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

                        auto texture = API::Texture().LoadFromMemory(reinterpret_cast<unsigned char*>(tex->pcData),
                                                                     tex->mWidth,
                                                                     uniqueKey);
                        if (texture)
                        {
                            m_textures[m] = texture;
                        }

                        System::Debug::DebugLogger::Log("Embedded");
                    }
                    else
                    {
                        std::string texname = texturedirectory + "/" + texpath;
                        auto texture        = API::Texture().Load(texname);
                        if (texture)
                        {
                            m_textures[m] = texture;
                        }

                        System::Debug::DebugLogger::Log("other Embedded");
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
}  // namespace Utility
