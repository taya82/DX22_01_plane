//インクルード=================================================
#include "DebugPrimitive.h"

#include <cmath>
#include <cstdint>
#include <vector>

#include "engine/BufferWriter.h"
#include "engine/Material.h"
#include "engine/MeshBuffer.h"
#include "engine/ShaderType.h"
#include "engine/system/render/RenderPipeline.h"
#include "engine/system/render/RenderSystem.h"

// API
#include "engine/api/ShaderManagerAPI.h"

namespace DSMath   = DirectX::SimpleMath;
namespace Render   = System::Render;
using BufferWriter = Graphics::Resources::BufferWriter;

namespace System
{
    namespace Debug
    {
        /// <summary>
        /// プリミティブの初期化
        /// </summary>
        void DebugPrimitive::Init()
        {
            s_data.pMtrl = std::make_shared<Graphics::Assets::Material>();

            s_data.pVS = API::Shader().Load(Graphics::Assets::ShaderType::Vertex, "assets/shader/vs/VS_Default.hlsl");
            s_data.pPS = API::Shader().Load(Graphics::Assets::ShaderType::Pixel, "assets/shader/ps/PS_Default.hlsl");

            MakeLine();
            MakeBox();
            MakeSphere();
            MakeWireBox();
            MakeWireSphere();
            MakeWireWheel();
        }

        /// <summary>
        /// プリミティブの終了処理
        /// </summary>
        void DebugPrimitive::Uninit()
        {
            s_data.pVS.reset();
            s_data.pPS.reset();
            s_data.pMtrl.reset();
            s_data.pLineMesh.reset();
            s_data.pBoxMesh.reset();
            s_data.pSphereMesh.reset();
            s_data.pWireBoxMesh.reset();
            s_data.pWireSphereMesh.reset();
            s_data.pWireWheelMesh.reset();
        }

        /// <summary>
        /// 線の描画
        /// </summary>
        void DebugPrimitive::DrawLines()
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            DSMath::Matrix data[2] = {s_data.world, s_data.world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            API::Shader().Bind(s_data.pVS);
            API::Shader().Bind(s_data.pPS);
            s_data.pMtrl->Bind();
            const bool result = s_data.pLineMesh->Modify(s_data.lineVtx);
            s_data.pLineMesh->Bind();

            Render::RenderSystem::GetDeviceContext()->Draw(s_data.lineIndex, 0);

            s_data.lineIndex = 0;
        }

        /// <summary>
        /// ボックスの描画
        /// </summary>
        void DebugPrimitive::DrawBox()
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            DSMath::Matrix data[2] = {s_data.world, s_data.world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            API::Shader().Bind(s_data.pVS);
            API::Shader().Bind(s_data.pPS);
            s_data.pMtrl->Bind();
            s_data.pBoxMesh->Bind();

            Render::RenderSystem::GetDeviceContext()->DrawIndexed(s_data.pBoxMesh->GetDesc().indexCount, 0, 0);
        }

        /// <summary>
        /// 球の描画
        /// </summary>
        void DebugPrimitive::DrawSphere()
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            DSMath::Matrix data[2] = {s_data.world, s_data.world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            API::Shader().Bind(s_data.pVS);
            API::Shader().Bind(s_data.pPS);
            s_data.pMtrl->Bind();
            s_data.pSphereMesh->Bind();

            Render::RenderSystem::GetDeviceContext()->DrawIndexed(s_data.pSphereMesh->GetDesc().indexCount, 0, 0);
        }

        /// <summary>
        /// ワイヤーフレームのボックスの描画
        /// </summary>
        void DebugPrimitive::DrawWireBox(bool depthEnable)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            Render::RenderPipeline::SetDepthEnable(depthEnable);

            DSMath::Matrix data[2] = {s_data.world, s_data.world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            API::Shader().Bind(s_data.pVS);
            API::Shader().Bind(s_data.pPS);
            s_data.pMtrl->Bind();
            s_data.pWireBoxMesh->Bind();

            Render::RenderSystem::GetDeviceContext()->DrawIndexed(s_data.pWireBoxMesh->GetDesc().indexCount, 0, 0);

            // デプスを無効にしている場合は、描画後に再度有効にする
            if (!depthEnable)
            {
                Render::RenderPipeline::SetDepthEnable(true);
            }
        }

        /// <summary>
        /// ワイヤーフレームの球の描画
        /// </summary>
        void DebugPrimitive::DrawWireSphere(bool depthEnable)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            Render::RenderPipeline::SetDepthEnable(depthEnable);

            DSMath::Matrix data[2] = {s_data.world, s_data.world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            API::Shader().Bind(s_data.pVS);
            API::Shader().Bind(s_data.pPS);
            s_data.pMtrl->Bind();
            s_data.pWireSphereMesh->Bind();

            Render::RenderSystem::GetDeviceContext()->DrawIndexed(s_data.pWireSphereMesh->GetDesc().indexCount, 0, 0);

            // デプスを無効にしている場合は、描画後に再度有効にする
            if (!depthEnable)
            {
                Render::RenderPipeline::SetDepthEnable(true);
            }
        }

        /// <summary>
        /// ワイヤーフレームのホイールの描画
        /// </summary>
        void DebugPrimitive::DrawWireWheel(bool depthEnable)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            Render::RenderPipeline::SetDepthEnable(depthEnable);

            DSMath::Matrix data[2] = {s_data.world, s_data.world.Invert()};
            BufferWriter::WriteBuffer("WorldBuffer", data);

            API::Shader().Bind(s_data.pVS);
            API::Shader().Bind(s_data.pPS);
            s_data.pMtrl->Bind();
            s_data.pWireWheelMesh->Bind();

            Render::RenderSystem::GetDeviceContext()->DrawIndexed(s_data.pWireWheelMesh->GetDesc().indexCount, 0, 0);

            // デプスを無効にしている場合は、描画後に再度有効にする
            if (!depthEnable)
            {
                Render::RenderPipeline::SetDepthEnable(true);
            }
        }

        /// <summary>
        /// 頂点シェーダーの設定
        /// </summary>
        /// <param name="vs">頂点シェーダーのアセット</param>
        void DebugPrimitive::SetVertexShader(std::shared_ptr<const Graphics::Assets::ShaderAsset> vs)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            s_data.pVS = std::move(vs);
        }

        /// <summary>
        /// ピクセルシェーダーの設定
        /// </summary>
        /// <param name="ps">ピクセルシェーダーのアセット</param>
        void DebugPrimitive::SetPixelShader(std::shared_ptr<const Graphics::Assets::ShaderAsset> ps)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            s_data.pPS = std::move(ps);
        }

        /// <summary>
        /// 色を設定
        /// </summary>
        /// <param name="color">設定する色</param>
        void DebugPrimitive::SetColor(const DSMath::Color& color)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            s_data.pMtrl->SetDiffuse(color);
            s_data.color = color;
        }

        /// <summary>
        /// ワールド行列を設定
        /// </summary>
        /// <param name="world">設定するワールド行列</param>
        void DebugPrimitive::SetWorldMatrix(const DSMath::Matrix& world)
        {
            std::lock_guard<std::mutex> lock(s_mutex);
            s_data.world = world;
        }

        /// <summary>
        /// 線を追加
        /// </summary>
        /// <param name="start">線の始点</param>
        /// <param name="end">線の終点</param>
        void DebugPrimitive::AddLine(const DSMath::Vector3& start, const DSMath::Vector3& end)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            if (s_data.lineIndex + 1 < Data::LineNum)
            {
                s_data.lineVtx[s_data.lineIndex].position = start;
                s_data.lineVtx[s_data.lineIndex].color    = s_data.color;
                ++s_data.lineIndex;
                s_data.lineVtx[s_data.lineIndex].position = end;
                s_data.lineVtx[s_data.lineIndex].color    = s_data.color;
                ++s_data.lineIndex;
            }
        }

        /// <summary>
        /// 線を追加（色指定あり）
        /// </summary>
        /// <param name="startPos">線の始点</param>
        /// <param name="startColor">線の始点の色</param>
        /// <param name="endPos">線の終点</param>
        /// <param name="endColor">線の終点の色</param>
        void DebugPrimitive::AddLine(const DSMath::Vector3& startPos,
                                     const DSMath::Color& startColor,
                                     const DSMath::Vector3& endPos,
                                     const DSMath::Color& endColor)
        {
            std::lock_guard<std::mutex> lock(s_mutex);

            if (s_data.lineIndex + 1 < Data::LineNum)
            {
                s_data.lineVtx[s_data.lineIndex].position = startPos;
                s_data.lineVtx[s_data.lineIndex].color    = startColor;
                ++s_data.lineIndex;
                s_data.lineVtx[s_data.lineIndex].position = endPos;
                s_data.lineVtx[s_data.lineIndex].color    = endColor;
                ++s_data.lineIndex;
            }
        }

        /// <summary>
        /// 線のメッシュを作成する内部関数
        /// </summary>
        void DebugPrimitive::MakeLine()
        {
            for (int i = 0; i < Data::LineNum; ++i)
            {
                s_data.lineVtx[i].position = DSMath::Vector3(0.0f, 0.0f, 0.0f);
                s_data.lineVtx[i].color    = DSMath::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
            }

            Graphics::Resources::MeshBuffer::Description desc = {};
            desc.pVertex                                      = s_data.lineVtx;
            desc.vertexSize                                   = sizeof(Graphics::Data::DefaultVertex);
            desc.vertexCount                                  = Data::LineNum;
            desc.isWrite                                      = true;
            desc.topology                                     = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
            s_data.lineIndex                                  = 0;
            s_data.pLineMesh                                  = std::make_shared<Graphics::Resources::MeshBuffer>();
            (void)s_data.pLineMesh->Create(desc);
        }

        /// <summary>
        /// ボックスのメッシュを作成する内部関数
        /// </summary>
        void DebugPrimitive::MakeBox()
        {
            constexpr float s = 0.5f;  // ハーフサイズ

            // --- 頂点データの作成 ---
            std::vector<Graphics::Data::DefaultVertex> boxVtx;
            boxVtx.resize(24);

            // 面の定義ヘルパー
            auto SetFace =
                [&](int offset, DSMath::Vector3 p0, DSMath::Vector3 p1, DSMath::Vector3 p2, DSMath::Vector3 p3)
            {
                boxVtx[offset + 0] = {p0, DSMath::Color(1, 1, 1, 1)};
                boxVtx[offset + 1] = {p1, DSMath::Color(1, 1, 1, 1)};
                boxVtx[offset + 2] = {p2, DSMath::Color(1, 1, 1, 1)};
                boxVtx[offset + 3] = {p3, DSMath::Color(1, 1, 1, 1)};
            };

            // 前面 (Z+)
            SetFace(0, {-s, s, s}, {s, s, s}, {-s, -s, s}, {s, -s, s});
            // 背面 (Z-)
            SetFace(4, {s, s, -s}, {-s, s, -s}, {s, -s, -s}, {-s, -s, -s});
            // 右面 (X+)
            SetFace(8, {s, s, s}, {s, s, -s}, {s, -s, s}, {s, -s, -s});
            // 左面 (X-)
            SetFace(12, {-s, s, -s}, {-s, s, s}, {-s, -s, -s}, {-s, -s, s});
            // 上面 (Y+)
            SetFace(16, {-s, s, -s}, {s, s, -s}, {-s, s, s}, {s, s, s});
            // 下面 (Y-)
            SetFace(20, {-s, -s, -s}, {s, -s, -s}, {-s, -s, s}, {s, -s, s});

            // --- インデックスデータの作成 ---
            std::vector<uint32_t> indices;
            indices.resize(36);
            int idx = 0;
            for (int i = 0; i < 6; ++i)
            {
                int offset     = i * 4;
                indices[idx++] = offset + 0;
                indices[idx++] = offset + 1;
                indices[idx++] = offset + 2;
                indices[idx++] = offset + 2;
                indices[idx++] = offset + 1;
                indices[idx++] = offset + 3;
            }

            Graphics::Resources::MeshBuffer::Description desc = {};
            desc.pVertex                                      = boxVtx.data();
            desc.vertexSize                                   = sizeof(Graphics::Data::DefaultVertex);
            desc.vertexCount                                  = static_cast<UINT>(boxVtx.size());
            desc.pIndex                                       = indices.data();
            desc.indexSize                                    = sizeof(uint32_t);
            desc.indexCount                                   = static_cast<UINT>(indices.size());
            desc.topology                                     = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
            s_data.pBoxMesh                                   = std::make_shared<Graphics::Resources::MeshBuffer>();
            (void)s_data.pBoxMesh->Create(desc);
        }

        /// <summary>
        /// 球のメッシュを作成する内部関数
        /// </summary>
        void DebugPrimitive::MakeSphere()
        {
            constexpr float radius     = 1.0f;  // 半径
            constexpr int tessellation = 16;    // 分割数

            int verticalSegments   = tessellation;
            int horizontalSegments = tessellation * 2;

            // --- 頂点データの作成 ---
            std::vector<Graphics::Data::DefaultVertex> sphereVtx;
            for (int i = 0; i <= verticalSegments; i++)
            {
                float latitude = (i * 3.1415926535f / verticalSegments) - 1.57079632679f;  // -PI/2 to PI/2
                float dy       = std::sin(latitude);
                float dxz      = std::cos(latitude);

                for (int j = 0; j <= horizontalSegments; j++)
                {
                    float longitude = j * 2.0f * 3.1415926535f / horizontalSegments;  // 0 to 2PI
                    float dx        = std::sin(longitude);
                    float dz        = std::cos(longitude);

                    dx *= dxz;
                    dz *= dxz;

                    DSMath::Vector3 normal(dx, dy, dz);
                    DSMath::Vector3 pos = normal * radius;

                    sphereVtx.emplace_back(pos, DSMath::Color(1, 1, 1, 1));
                }
            }

            // --- インデックスデータの作成 ---
            std::vector<uint32_t> indices;
            int stride = horizontalSegments + 1;
            for (int i = 0; i < verticalSegments; i++)
            {
                for (int j = 0; j < horizontalSegments; j++)
                {
                    int nextI = i + 1;
                    int nextJ = j + 1;

                    indices.emplace_back(i * stride + j);
                    indices.emplace_back(nextI * stride + j);
                    indices.emplace_back(i * stride + nextJ);

                    indices.emplace_back(i * stride + nextJ);
                    indices.emplace_back(nextI * stride + j);
                    indices.emplace_back(nextI * stride + nextJ);
                }
            }

            Graphics::Resources::MeshBuffer::Description desc = {};
            desc.pVertex                                      = sphereVtx.data();
            desc.vertexSize                                   = sizeof(Graphics::Data::DefaultVertex);
            desc.vertexCount                                  = static_cast<UINT>(sphereVtx.size());
            desc.pIndex                                       = indices.data();
            desc.indexSize                                    = sizeof(uint32_t);
            desc.indexCount                                   = static_cast<UINT>(indices.size());
            desc.topology                                     = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
            s_data.pSphereMesh                                = std::make_shared<Graphics::Resources::MeshBuffer>();
            (void)s_data.pSphereMesh->Create(desc);
        }

        /// <summary>
        /// ワイヤーボックスのメッシュを作成する内部関数
        /// </summary>
        void DebugPrimitive::MakeWireBox()
        {
            constexpr float s = 0.5f;  // ハーフサイズ

            // 8つの頂点
            std::vector<Graphics::Data::DefaultVertex> wireBoxVtx;
            wireBoxVtx.resize(8);
            wireBoxVtx[0] = {DSMath::Vector3(-s, -s, -s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[1] = {DSMath::Vector3(s, -s, -s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[2] = {DSMath::Vector3(s, s, -s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[3] = {DSMath::Vector3(-s, s, -s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[4] = {DSMath::Vector3(-s, -s, s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[5] = {DSMath::Vector3(s, -s, s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[6] = {DSMath::Vector3(s, s, s), DSMath::Color(1, 1, 1, 1)};
            wireBoxVtx[7] = {DSMath::Vector3(-s, s, s), DSMath::Color(1, 1, 1, 1)};

            // 12本の辺（24インデックス）
            std::vector<uint32_t> indices;
            indices = {
                0, 1, 1, 2, 2, 3, 3, 0,  // 奥の面
                4, 5, 5, 6, 6, 7, 7, 4,  // 手前の面
                0, 4, 1, 5, 2, 6, 3, 7   // 繋ぎの辺
            };

            // --- MeshBuffer 生成 ---
            Graphics::Resources::MeshBuffer::Description desc {};
            desc.pVertex        = wireBoxVtx.data();
            desc.vertexSize     = sizeof(Graphics::Data::DefaultVertex);
            desc.vertexCount    = static_cast<UINT>(wireBoxVtx.size());
            desc.pIndex         = indices.data();
            desc.indexSize      = sizeof(uint32_t);
            desc.indexCount     = static_cast<UINT>(indices.size());
            desc.topology       = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
            s_data.pWireBoxMesh = std::make_shared<Graphics::Resources::MeshBuffer>();
            (void)s_data.pWireBoxMesh->Create(desc);
        }

        /// <summary>
        /// ワイヤースフィアのメッシュを作成する内部関数
        /// </summary>
        void DebugPrimitive::MakeWireSphere()
        {
            constexpr float radius     = 1.0f;  // 半径
            constexpr int tessellation = 16;    // 分割数

            int segments = tessellation * 2;  // 円の分割数

            // X, Y, Z軸の3つの円を描画するための頂点を生成
            std::vector<Graphics::Data::DefaultVertex> wireSphereVtx;
            std::vector<uint32_t> indices;

            for (int ring = 0; ring < 3; ++ring)
            {
                for (int i = 0; i < segments; ++i)
                {
                    float theta = (float)i * (DirectX::XM_2PI / segments);
                    float c     = cosf(theta) * radius;
                    float s     = sinf(theta) * radius;

                    DSMath::Vector3 pos;
                    if (ring == 0)
                    {
                        pos = DSMath::Vector3(c, s, 0);  // XY平面 (Z軸リング)
                    }
                    if (ring == 1)
                    {
                        pos = DSMath::Vector3(0, c, s);  // YZ平面 (X軸リング)
                    }
                    if (ring == 2)
                    {
                        pos = DSMath::Vector3(c, 0, s);  // XZ平面 (Y軸リング)
                    }

                    wireSphereVtx.emplace_back(pos, DSMath::Color(1, 1, 1, 1));

                    // 線分を結ぶインデックス (i と i+1)
                    int currentIdx = ring * segments + i;
                    int nextIdx    = ring * segments + ((i + 1) % segments);
                    indices.emplace_back(currentIdx);
                    indices.emplace_back(nextIdx);
                }
            }

            // --- MeshBuffer 生成 ---
            Graphics::Resources::MeshBuffer::Description desc {};
            desc.pVertex           = wireSphereVtx.data();
            desc.vertexSize        = sizeof(Graphics::Data::DefaultVertex);
            desc.vertexCount       = static_cast<UINT>(wireSphereVtx.size());
            desc.pIndex            = indices.data();
            desc.indexSize         = sizeof(uint32_t);
            desc.indexCount        = static_cast<UINT>(indices.size());
            desc.topology          = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
            s_data.pWireSphereMesh = std::make_shared<Graphics::Resources::MeshBuffer>();
            (void)s_data.pWireSphereMesh->Create(desc);
        }

        /// <summary>
        /// ワイヤーホイールのメッシュを作成する内部関数
        /// </summary>
        void DebugPrimitive::MakeWireWheel()
        {
            constexpr float radius       = 1.0f;  // 半径
            constexpr float halfWidth    = 0.5f;  // 幅の半分（車軸はX軸）
            constexpr uint32_t segments  = 32;    // 円周の分割数
            constexpr uint32_t sideLines = 8;     // 左右の円周を結ぶ線の数

            std::vector<Graphics::Data::DefaultVertex> wireWheelVtx;
            std::vector<uint32_t> indices;
            wireWheelVtx.reserve(segments * 2);
            indices.reserve(segments * 4 + sideLines * 2);

            // X = -0.5 と X = +0.5 に、YZ平面の円を作成する
            for (uint32_t ring = 0; ring < 2; ++ring)
            {
                const float x = (ring == 0) ? -halfWidth : halfWidth;
                for (uint32_t i = 0; i < segments; ++i)
                {
                    const float theta = static_cast<float>(i) * (DirectX::XM_2PI / segments);
                    const float y     = std::cos(theta) * radius;
                    const float z     = std::sin(theta) * radius;

                    wireWheelVtx.emplace_back(DSMath::Vector3(x, y, z), DSMath::Color(1, 1, 1, 1));

                    indices.emplace_back(ring * segments + i);
                    indices.emplace_back(ring * segments + (i + 1) % segments);
                }
            }

            // 左右の円周を結び、タイヤの幅を表示する
            for (uint32_t i = 0; i < sideLines; ++i)
            {
                const uint32_t index = i * segments / sideLines;
                indices.emplace_back(index);
                indices.emplace_back(segments + index);
            }

            Graphics::Resources::MeshBuffer::Description desc {};
            desc.pVertex          = wireWheelVtx.data();
            desc.vertexSize       = sizeof(Graphics::Data::DefaultVertex);
            desc.vertexCount      = static_cast<UINT>(wireWheelVtx.size());
            desc.pIndex           = indices.data();
            desc.indexSize        = sizeof(uint32_t);
            desc.indexCount       = static_cast<UINT>(indices.size());
            desc.topology         = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
            s_data.pWireWheelMesh = std::make_shared<Graphics::Resources::MeshBuffer>();
            (void)s_data.pWireWheelMesh->Create(desc);
        }
    }  // namespace Debug
}  // namespace System