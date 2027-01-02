//インクルード=================================================
#include <memory>
#include <span>
#include <utility>

#include "Engine/Common/Math/Bounds.h"
#include "Engine/Common/Math/MathTypes.h"
#include "Engine/Graphics/Assets/AssetLoader.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Data/BinaryMeshData.h"
#include "Engine/System/Debug/Logger.h"
#include "StaticMesh.h"

// API
#include "Engine/API/TextureManagerAPI.h"

namespace Graphics
{
    namespace Resources
    {
        namespace
        {
            /// <summary>
            /// 最小座標と最大座標から境界箱を作成する
            /// </summary>
            /// <param name="bounds">バイナリメッシュの境界情報</param>
            /// <returns>中心座標と各軸の広がりで表した境界箱</returns>
            [[nodiscard]] Common::Math::Bounds ToBounds(const MeshFormat::Bounds& bounds)
            {
                const Common::Math::Vector3 minimum(bounds.minimum.data());
                const Common::Math::Vector3 maximum(bounds.maximum.data());
                return Common::Math::Bounds((minimum + maximum) * 0.5f, (maximum - minimum) * 0.5f);
            }

            /// <summary>
            /// 初期ローカル行列と親子関係からノード階層を復元する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <param name="buildResult">メッシュの構築結果の格納先</param>
            void RestoreNodes(const Data::BinaryMeshData& data, Data::MeshBuildResult& buildResult)
            {
                // 親ノードが子ノードより先に格納され、先頭がルートノードになる。
                buildResult.rootNodeIndex = 0;
                buildResult.nodes.resize(data.nodes.size());
                for (std::size_t i = 0; i < data.nodes.size(); ++i)
                {
                    const auto& source = data.nodes[i];
                    auto& node         = buildResult.nodes[i];

                    // 行列は ModelConverter で行ベクトル形式に変換済み。
                    node.name                  = data.GetString(source.name);
                    node.initialLocalTransform = Common::Math::Matrix(source.localTransform.data());

                    if (source.parentIndex != MeshFormat::INVALID_INDEX)
                    {
                        node.parentIndex = source.parentIndex;
                        buildResult.nodes[node.parentIndex].childIndices.push_back(i);
                    }
                }
            }

            /// <summary>
            /// 描画順にサブセットを復元し、ノードの境界箱と地形の描画区画を設定する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <param name="buildResult">メッシュの構築結果の格納先</param>
            void RestoreSubsets(const Data::BinaryMeshData& data, Data::MeshBuildResult& buildResult)
            {
                buildResult.subsets.reserve(data.subsets.size());
                for (const auto& source : data.subsets)
                {
                    const auto& mesh     = data.meshes[source.meshIndex];
                    auto& subset         = buildResult.subsets.emplace_back();
                    subset.meshName      = data.GetString(mesh.name);
                    subset.materialName  = data.GetString(data.materials[mesh.materialIndex].name);
                    subset.materialIndex = mesh.materialIndex;
                    subset.vertexBase    = mesh.vertexBase;
                    subset.vertexNum     = mesh.vertexCount;
                    subset.indexBase     = mesh.indexBase;
                    subset.indexNum      = mesh.indexCount;

                    if (source.nodeIndex != MeshFormat::INVALID_INDEX)
                    {
                        subset.nodeIndex        = source.nodeIndex;
                        subset.useNodeTransform = mesh.boneCount == 0;
                    }

                    // 同じノードに属するメッシュの境界をまとめ、車輪などの中心位置の計算に使用する。
                    if (subset.useNodeTransform)
                    {
                        auto& bounds = buildResult.nodes[subset.nodeIndex].localBounds;
                        if (!bounds)
                        {
                            bounds = ToBounds(mesh.bounds);
                        }
                        else
                        {
                            const auto minimum = Common::Math::Vector3::Min(bounds->GetMin(), Common::Math::Vector3(mesh.bounds.minimum.data()));
                            const auto maximum = Common::Math::Vector3::Max(bounds->GetMax(), Common::Math::Vector3(mesh.bounds.maximum.data()));
                            bounds             = Common::Math::Bounds((minimum + maximum) * 0.5f, (maximum - minimum) * 0.5f);
                        }
                    }

                    // 変換時に分割された地形は、区画ごとの描画範囲と境界をそのまま使用する。
                    subset.ranges.reserve(mesh.rangeCount);
                    for (const auto& range : std::span(data.ranges).subspan(mesh.rangeBase, mesh.rangeCount))
                    {
                        subset.ranges.push_back({range.indexBase, range.indexCount, ToBounds(range.bounds)});
                    }
                }
            }

            /// <summary>
            /// 拡散色テクスチャを取得する。未指定の場合はベースカラーを使用する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <param name="material">検索対象のマテリアル</param>
            /// <returns>テクスチャ情報のポインタ。該当するテクスチャがない場合はnullptr</returns>
            [[nodiscard]] const MeshFormat::Texture* FindColorTexture(const Data::BinaryMeshData& data, const MeshFormat::Material& material)
            {
                const MeshFormat::Texture* pSelectedTexture = nullptr;
                for (const auto& texture : std::span(data.textures).subspan(material.textureBase, material.textureCount))
                {
                    if (texture.type == MeshFormat::TextureType::Diffuse || (!pSelectedTexture && texture.type == MeshFormat::TextureType::BaseColor))
                    {
                        pSelectedTexture = &texture;
                    }
                }

                return pSelectedTexture;
            }

            /// <summary>
            /// マテリアルを復元し、外部ファイルまたは内蔵画像からテクスチャを読み込む
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <param name="filename">メッシュファイルのパス</param>
            /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
            /// <param name="buildResult">メッシュの構築結果の格納先</param>
            /// <returns>すべてのマテリアルを復元できた場合はtrue</returns>
            [[nodiscard]] bool RestoreMaterials(const Data::BinaryMeshData& data,
                                                const std::string& filename,
                                                const std::string& textureDirectory,
                                                Data::MeshBuildResult& buildResult)
            {
                buildResult.materials.reserve(data.materials.size());
                for (const auto& source : data.materials)
                {
                    Assets::Material::Data material {};
                    material.ambient   = Common::Math::Color(source.ambient.data());
                    material.diffuse   = Common::Math::Color(source.diffuse.data());
                    material.specular  = Common::Math::Color(source.specular.data());
                    material.emission  = Common::Math::Color(source.emission.data());
                    material.shininess = source.shininess;

                    Assets::Material::TextureData texture {};
                    if (const auto* pColorTexture = FindColorTexture(data, source))
                    {
                        texture.textureName = data.GetString(pColorTexture->name);
                        if (pColorTexture->imageIndex == MeshFormat::INVALID_INDEX)
                        {
                            // テクスチャのディレクトリが未指定の場合はモデルと同じディレクトリを使用する。
                            const auto directory =
                                textureDirectory.empty() ? filename.substr(0, filename.find_last_of("/\\") + 1) : textureDirectory + "/";
                            texture.pTexture = Assets::LoadTexture(directory + texture.textureName);
                        }
                        else
                        {
                            const auto& image   = data.images[pColorTexture->imageIndex];
                            const auto bytes    = std::span(data.imageData).subspan(image.byteOffset, image.byteCount);
                            const auto cacheKey = filename + "::" + std::to_string(pColorTexture->imageIndex);

                            // 高さが0の内蔵画像は圧縮形式、それ以外は展開済みのBGRA8形式。
                            if (image.height == 0)
                            {
                                texture.pTexture = Assets::LoadTextureFromMemory(bytes.data(), static_cast<int>(bytes.size()), cacheKey);
                            }
                            else
                            {
                                texture.pTexture = API::Texture().LoadFromBGRA(bytes, image.width, image.height, cacheKey);
                            }
                        }

                        if (!texture.pTexture)
                        {
                            System::Debug::Logger::Error("Missing mesh texture: ", filename, " ", texture.textureName);
                            return false;
                        }

                        material.textureEnable = TRUE;
                    }

                    auto asset = std::make_shared<Assets::Material>();
                    if (const bool result = asset->Create(material, std::move(texture)); result == false)
                    {
                        return false;
                    }

                    buildResult.materials.emplace_back(std::move(asset));
                }

                return true;
            }
        }  // namespace

        /// <summary>
        /// バイナリファイルから静的メッシュを読み込む
        /// </summary>
        /// <param name="filename">メッシュファイルのパス</param>
        /// <param name="textureDirectory">テクスチャのディレクトリパス</param>
        /// <returns>メッシュの構築結果。失敗した場合はstd::nullopt</returns>
        std::optional<Graphics::Data::MeshBuildResult> StaticMesh::LoadBinary(const std::string& filename, const std::string& textureDirectory)
        {
            auto data = Data::LoadBinaryMesh(filename);
            if (!data)
            {
                return std::nullopt;
            }

            Graphics::Data::MeshBuildResult buildResult;
            buildResult.bounds = ToBounds(data->header.bounds);
            RestoreNodes(*data, buildResult);
            RestoreSubsets(*data, buildResult);

            if (!RestoreMaterials(*data, filename, textureDirectory, buildResult))
            {
                return std::nullopt;
            }

            // 頂点共有と座標系変換は完了しているため、描画用の配列に所有権を移す。
            m_vertices = std::move(data->vertices);
            m_indices  = std::move(data->indices);

            return buildResult;
        }
    }  // namespace Resources
}  // namespace Graphics
