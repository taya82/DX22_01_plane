//インクルード=================================================
#include "BinaryMeshData.h"

#include <algorithm>
#include <bit>
#include <climits>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string_view>

#include "Engine/System/Debug/Logger.h"

namespace Graphics
{
    namespace Data
    {
        namespace
        {
            using Index = MeshFormat::Index;

            constexpr Index MAX_TEXTURE_SIZE   = 16384;  // D3D11の2Dテクスチャの最大サイズ
            constexpr Index MAX_GRID_DIVISIONS = 64;     // 地形の各軸の最大分割数

            // ファイルから描画用の配列へ直接読み込むため、頂点レイアウトの変更を検出する。
            static_assert(MeshFormat::IsRecord<StandardVertex, sizeof(MeshFormat::Vertex)>);
            static_assert(offsetof(StandardVertex, position) == offsetof(MeshFormat::Vertex, position));
            static_assert(offsetof(StandardVertex, normal) == offsetof(MeshFormat::Vertex, normal));
            static_assert(offsetof(StandardVertex, color) == offsetof(MeshFormat::Vertex, color));
            static_assert(offsetof(StandardVertex, uv) == offsetof(MeshFormat::Vertex, uv));

            /// <summary>
            /// ファイルの格納順に各配列と要素数を指定して処理を呼び出す
            /// </summary>
            /// <typeparam name="Function">配列と要素数を受け取る関数の型</typeparam>
            /// <param name="data">各配列の格納先</param>
            /// <param name="visit">サイズ計算または読み込みを行う処理</param>
            template<typename Function>
            void VisitArrays(BinaryMeshData& data, Function visit)
            {
                const auto& header = data.header;
                visit(data.vertices, header.vertexCount);
                visit(data.indices, header.indexCount);
                visit(data.meshes, header.meshCount);
                visit(data.nodes, header.nodeCount);
                visit(data.subsets, header.subsetCount);
                visit(data.ranges, header.rangeCount);
                visit(data.materials, header.materialCount);
                visit(data.textures, header.textureCount);
                visit(data.images, header.imageCount);
                visit(data.bones, header.boneCount);
                visit(data.weights, header.weightCount);
                visit(data.strings, header.stringBytes);
                visit(data.imageData, header.imageBytes);
            }

            /// <summary>
            /// 境界箱の最小座標と最大座標が正しく、中心と広がりを計算できるか判定する
            /// </summary>
            /// <param name="bounds">検証する境界箱</param>
            /// <returns>有効な境界箱の場合はtrue</returns>
            [[nodiscard]] bool IsValidBounds(const MeshFormat::Bounds& bounds)
            {
                for (int axis = 0; axis < 3; ++axis)
                {
                    const float low  = bounds.minimum[axis];
                    const float high = bounds.maximum[axis];
                    if (low > high || !std::isfinite(high - low) || !std::isfinite(high + low))
                    {
                        return false;
                    }
                }

                return true;
            }

            /// <summary>
            /// 配列の全要素が有限値かどうかを判定する
            /// </summary>
            /// <param name="values">検証する浮動小数点数の配列</param>
            /// <returns>全要素が有限値の場合はtrue</returns>
            [[nodiscard]] bool IsFinite(const auto& values)
            {
                return std::ranges::all_of(values,
                                           [](float value)
                                           {
                                               return std::isfinite(value);
                                           });
            }

            /// <summary>
            /// 配列の参照範囲を検証し、次の開始位置を更新する
            /// </summary>
            /// <param name="base">参照を開始するインデックス</param>
            /// <param name="count">参照する要素数</param>
            /// <param name="total">配列全体の要素数</param>
            /// <param name="next">次の範囲の開始位置。検証に成功した場合のみ更新する</param>
            /// <returns>直前の範囲に続き、配列内に収まる場合はtrue</returns>
            [[nodiscard]] bool ValidateAndAdvanceRange(Index base, Index count, Index total, Index& next)
            {
                if (base != next || base > total || count > total - base)
                {
                    return false;
                }

                next += count;
                return true;
            }

            /// <summary>
            /// 文字列テーブル内の文字列の先頭を参照しているか判定する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <param name="offset">文字列テーブルの先頭からのバイト数</param>
            /// <returns>有効なオフセットの場合はtrue</returns>
            [[nodiscard]] bool IsValidStringOffset(const BinaryMeshData& data, Index offset)
            {
                // 呼び出し前に文字列テーブル末尾のNULを確認済み。
                return offset < data.strings.size() && (offset == 0 || data.strings[offset - 1] == '\0');
            }

            /// <summary>
            /// 頂点、インデックス、描画区画、ボーンの参照範囲を検証する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <returns>検証に成功した場合はtrue</returns>
            [[nodiscard]] bool ValidateGeometry(const BinaryMeshData& data)
            {
                const auto& header = data.header;

                Index vertexEnd = 0;
                Index indexEnd  = 0;
                Index rangeEnd  = 0;
                Index boneEnd   = 0;
                Index weightEnd = 0;

                for (const auto& mesh : data.meshes)
                {
                    if (!IsValidStringOffset(data, mesh.name) || mesh.materialIndex >= header.materialCount || !IsValidBounds(mesh.bounds)
                        || mesh.vertexCount == 0 || mesh.indexCount == 0 || mesh.indexCount % 3 != 0)
                    {
                        return false;
                    }

                    // 各メッシュのデータは、対応する配列の先頭から順番に格納されている。
                    if (!ValidateAndAdvanceRange(mesh.vertexBase, mesh.vertexCount, header.vertexCount, vertexEnd)
                        || !ValidateAndAdvanceRange(mesh.indexBase, mesh.indexCount, header.indexCount, indexEnd)
                        || !ValidateAndAdvanceRange(mesh.rangeBase, mesh.rangeCount, header.rangeCount, rangeEnd)
                        || !ValidateAndAdvanceRange(mesh.boneBase, mesh.boneCount, header.boneCount, boneEnd))
                    {
                        return false;
                    }

                    if (mesh.rangeCount > header.gridDivisions * header.gridDivisions || (mesh.rangeCount != 0 && mesh.boneCount != 0))
                    {
                        return false;
                    }

                    // インデックスはメッシュ内の頂点番号を参照する。
                    for (Index i = mesh.indexBase; i < indexEnd; ++i)
                    {
                        if (data.indices[i] >= mesh.vertexCount)
                        {
                            return false;
                        }
                    }

                    // 分割済みの区画がサブセット全体を過不足なく覆っているか確認する。
                    Index nextIndex = mesh.indexBase;
                    for (Index i = mesh.rangeBase; i < rangeEnd; ++i)
                    {
                        const auto& cell = data.ranges[i];
                        if (cell.indexCount == 0 || cell.indexCount % 3 != 0 || !IsValidBounds(cell.bounds)
                            || !ValidateAndAdvanceRange(cell.indexBase, cell.indexCount, indexEnd, nextIndex))
                        {
                            return false;
                        }
                    }

                    if (mesh.rangeCount != 0 && nextIndex != indexEnd)
                    {
                        return false;
                    }

                    for (Index i = mesh.boneBase; i < boneEnd; ++i)
                    {
                        const auto& bone = data.bones[i];
                        if (!IsValidStringOffset(data, bone.name)
                            || (bone.nodeIndex != MeshFormat::INVALID_INDEX && bone.nodeIndex >= header.nodeCount) || !IsFinite(bone.offsetMatrix)
                            || !ValidateAndAdvanceRange(bone.weightBase, bone.weightCount, header.weightCount, weightEnd))
                        {
                            return false;
                        }

                        for (Index j = bone.weightBase; j < weightEnd; ++j)
                        {
                            if (data.weights[j].vertexIndex >= mesh.vertexCount || !std::isfinite(data.weights[j].weight))
                            {
                                return false;
                            }
                        }
                    }
                }

                return vertexEnd == header.vertexCount && indexEnd == header.indexCount && rangeEnd == header.rangeCount
                       && boneEnd == header.boneCount && weightEnd == header.weightCount;
            }

            /// <summary>
            /// マテリアルの各パラメータとテクスチャの参照先を検証する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <returns>検証に成功した場合はtrue</returns>
            [[nodiscard]] bool ValidateMaterials(const BinaryMeshData& data)
            {
                Index imageEnd = 0;
                for (const auto& image : data.images)
                {
                    if (!IsValidStringOffset(data, image.formatHint) || image.byteCount == 0 || image.byteCount > INT_MAX
                        || !ValidateAndAdvanceRange(image.byteOffset, image.byteCount, data.header.imageBytes, imageEnd))
                    {
                        return false;
                    }

                    // 非圧縮画像は1ピクセルあたり4バイトのBGRA8形式。
                    if (image.width != 0 || image.height != 0)
                    {
                        if (image.width == 0 || image.height == 0 || image.width > MAX_TEXTURE_SIZE || image.height > MAX_TEXTURE_SIZE
                            || image.width * image.height * 4 != image.byteCount)
                        {
                            return false;
                        }
                    }
                }

                if (imageEnd != data.header.imageBytes)
                {
                    return false;
                }

                for (const auto& texture : data.textures)
                {
                    if (!IsValidStringOffset(data, texture.name) || texture.type > MeshFormat::TextureType::BaseColor)
                    {
                        return false;
                    }

                    if (texture.imageIndex == MeshFormat::INVALID_INDEX)
                    {
                        const std::string_view name(data.GetString(texture.name));
                        if (name.empty() || name == "." || name == ".." || name.find_first_of("/\\:") != std::string_view::npos)
                        {
                            return false;
                        }
                    }
                    else if (texture.imageIndex >= data.images.size())
                    {
                        return false;
                    }
                }

                Index textureEnd = 0;
                for (const auto& material : data.materials)
                {
                    if (!IsValidStringOffset(data, material.name) || !IsFinite(material.ambient) || !IsFinite(material.diffuse)
                        || !IsFinite(material.specular) || !IsFinite(material.emission) || !std::isfinite(material.shininess))
                    {
                        return false;
                    }

                    if (!ValidateAndAdvanceRange(material.textureBase, material.textureCount, data.header.textureCount, textureEnd))
                    {
                        return false;
                    }
                }

                return textureEnd == data.header.textureCount;
            }

            /// <summary>
            /// ノード階層、サブセット、頂点データ、マテリアルの整合性を検証する
            /// </summary>
            /// <param name="data">読み込んだバイナリメッシュデータ</param>
            /// <returns>検証に成功した場合はtrue</returns>
            [[nodiscard]] bool ValidateModel(const BinaryMeshData& data)
            {
                if (data.strings.empty() || data.strings.back() != '\0' || !IsValidBounds(data.header.bounds))
                {
                    return false;
                }

                // ルート以外のノードは、自分より前に格納された親ノードを参照する。
                for (std::size_t i = 0; i < data.nodes.size(); ++i)
                {
                    const auto& node = data.nodes[i];
                    if (!IsValidStringOffset(data, node.name) || !IsFinite(node.localTransform)
                        || (i == 0 ? node.parentIndex != MeshFormat::INVALID_INDEX : node.parentIndex >= i))
                    {
                        return false;
                    }
                }

                for (const auto& subset : data.subsets)
                {
                    if (subset.meshIndex >= data.meshes.size()
                        || (subset.nodeIndex != MeshFormat::INVALID_INDEX && subset.nodeIndex >= data.nodes.size()))
                    {
                        return false;
                    }
                }

                for (const auto& vertex : data.vertices)
                {
                    if (!IsFinite(std::bit_cast<std::array<float, 12>>(vertex)))
                    {
                        return false;
                    }
                }

                return ValidateGeometry(data) && ValidateMaterials(data);
            }
        }  // namespace

        /// <summary>
        /// MESH v1を読み込む。破損したデータをGPUやPhysXへ渡さないよう、全配列を検証してから返す。
        /// </summary>
        /// <param name="filename">メッシュファイルのパス</param>
        /// <returns>検証済みのメッシュデータ。読み込み失敗時はstd::nullopt</returns>
        std::optional<BinaryMeshData> LoadBinaryMesh(const std::string& filename)
        {
            const auto loadError = [&filename](const char* reason)
            {
                System::Debug::Logger::Error("LoadBinaryMesh: ", filename, " ", reason);
                return std::nullopt;
            };

            constexpr std::string_view EXTENSION = ".mesh";
            if (filename.size() < EXTENSION.size() || _stricmp(filename.c_str() + (filename.size() - EXTENSION.size()), EXTENSION.data()) != 0)
            {
                return loadError("Expected a .mesh file.");
            }

            try
            {
                const std::filesystem::path filePath(std::u8string(filename.begin(), filename.end()));
                std::ifstream file(filePath, std::ios::binary | std::ios::ate);
                const std::streamoff fileSize = file.tellg();
                if (!file || fileSize < static_cast<std::streamoff>(sizeof(MeshFormat::Header)))
                {
                    return loadError("File not found or incomplete header.");
                }

                BinaryMeshData data {};
                auto& header = data.header;
                if (!file.seekg(0).read(reinterpret_cast<char*>(&header), sizeof(header)) || header.magic != MeshFormat::MAGIC
                    || header.version != MeshFormat::VERSION)
                {
                    return loadError("Invalid MESH signature or unsupported version.");
                }

                if (header.meshCount == 0 || header.nodeCount == 0 || header.subsetCount == 0 || header.materialCount == 0
                    || header.gridDivisions == 1 || header.gridDivisions > MAX_GRID_DIVISIONS)
                {
                    return loadError("Invalid header counts.");
                }

                // D3D11のバッファサイズは32ビットの符号なし整数で指定する。
                if (header.vertexCount == 0 || header.vertexCount > UINT_MAX / sizeof(StandardVertex) || header.indexCount == 0
                    || header.indexCount > UINT_MAX / sizeof(Index))
                {
                    return loadError("Invalid header counts.");
                }

                // 配列の確保前に64ビットでファイル全体のサイズを照合する。
                std::uint64_t expectedSize = sizeof(header);
                VisitArrays(data,
                            [&](const auto& array, Index count)
                            {
                                expectedSize += static_cast<std::uint64_t>(count) * sizeof(array.front());
                            });

                if (expectedSize != static_cast<std::uint64_t>(fileSize))
                {
                    return loadError("File size does not match header.");
                }

                // 配列ごとに一括で読み込み、途中で失敗した場合は例外処理で破棄する。
                file.exceptions(std::ios::failbit | std::ios::badbit);
                VisitArrays(data,
                            [&](auto& array, Index count)
                            {
                                if (count != 0)
                                {
                                    array.resize(count);
                                    file.read(reinterpret_cast<char*>(array.data()), static_cast<std::streamsize>(count) * sizeof(array.front()));
                                }
                            });

                if (!ValidateModel(data))
                {
                    return loadError("Invalid geometry, node hierarchy or material data.");
                }

                return data;
            }
            catch (const std::exception& e)
            {
                return loadError(e.what());
            }
        }
    }  // namespace Data
}  // namespace Graphics
