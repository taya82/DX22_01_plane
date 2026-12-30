#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

// ゲームと変換ツールで共有するファイル定義。AssimpやDirectXの型には依存しない。
namespace MeshFormat
{
    using Index   = std::uint32_t;
    using Vector3 = std::array<float, 3>;
    using Color   = std::array<float, 4>;
    using Matrix  = std::array<float, 16>;  // 行優先、行ベクトル

    inline constexpr std::array<char, 4> MAGIC = {'M', 'E', 'S', 'H'};
    inline constexpr Index VERSION             = 1;
    inline constexpr Index INVALID_INDEX       = 0xffffffffu;

    struct Bounds
    {
        Vector3 minimum;
        Vector3 maximum;
    };

    // ヘッダーの直後に、下記の個数フィールドと同じ順で各配列を隙間なく格納する。
    struct Header
    {
        std::array<char, 4> magic = MAGIC;
        Index version             = VERSION;
        Index gridDivisions;
        Index vertexCount;
        Index indexCount;
        Index meshCount;
        Index nodeCount;
        Index subsetCount;
        Index rangeCount;
        Index materialCount;
        Index textureCount;
        Index imageCount;
        Index boneCount;
        Index weightCount;
        Index stringBytes;
        Index imageBytes;
        Bounds bounds;  // 初期姿勢のモデル空間
    };

    // StandardVertexと同じレイアウト。頂点はメッシュローカル空間。
    struct Vertex
    {
        Vector3 position;
        Vector3 normal;
        Color color;
        std::array<float, 2> uv;

        bool operator==(const Vertex&) const = default;
    };

    struct Mesh
    {
        Index name;
        Index materialIndex;
        Index vertexBase;
        Index vertexCount;
        Index indexBase;
        Index indexCount;
        Index rangeBase;
        Index rangeCount;
        Index boneBase;
        Index boneCount;
        Bounds bounds;
    };

    struct Node
    {
        Index name;
        Index parentIndex;
        Matrix localTransform;
    };

    // 複数ノードが同じメッシュを参照できる。未参照メッシュのnodeIndexはINVALID_INDEX。
    struct Subset
    {
        Index meshIndex;
        Index nodeIndex;
    };

    struct Range
    {
        Index indexBase;
        Index indexCount;
        Bounds bounds;
    };

    struct Material
    {
        Index name;
        Color ambient;
        Color diffuse;
        Color specular;
        Color emission;
        float shininess;
        Index textureBase;
        Index textureCount;
    };

    enum class TextureType : Index
    {
        Diffuse   = 0,
        Normal    = 1,
        Specular  = 2,
        Emissive  = 3,
        Metalness = 4,
        Roughness = 5,
        Occlusion = 6,
        Height    = 7,
        Opacity   = 8,
        BaseColor = 9
    };

    struct Texture
    {
        TextureType type;
        Index name;
        Index imageIndex;  // 外部ファイルはINVALID_INDEX
    };

    struct Image
    {
        Index byteOffset;
        Index byteCount;
        Index width;  // 圧縮済み画像は幅・高さともに0
        Index height;
        Index formatHint;
    };

    struct Bone
    {
        Index name;
        Index nodeIndex;
        Matrix offsetMatrix;
        Index weightBase;
        Index weightCount;
    };

    struct Weight
    {
        Index vertexIndex;  // メッシュ内の頂点番号
        float weight;
    };

    static_assert(std::endian::native == std::endian::little);
    static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559);

    template<class T, std::size_t Size>
    inline constexpr bool IsRecord = std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T> && sizeof(T) == Size;

    static_assert(IsRecord<Header, 88> && IsRecord<Vertex, 48> && IsRecord<Mesh, 64>);
    static_assert(offsetof(Vertex, position) == 0 && offsetof(Vertex, normal) == 12 && offsetof(Vertex, color) == 24 && offsetof(Vertex, uv) == 40);
    static_assert(IsRecord<Node, 72> && IsRecord<Subset, 8> && IsRecord<Range, 32>);
    static_assert(IsRecord<Material, 80> && IsRecord<Texture, 12> && IsRecord<Image, 20>);
    static_assert(IsRecord<Bone, 80> && IsRecord<Weight, 8>);
}  // namespace MeshFormat
