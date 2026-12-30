//インクルード=================================================
#include "MeshRenderer.h"
#include "Engine/System/Render/GPUProfiler.h"
#if defined(ENABLE_PROFILER)
#include "Engine/Game/Object/Car.h"
#endif
#include <d3d11.h>

#include <algorithm>
#include <array>
#include <cmath>

#include "Engine/Game/Object/GameObject.h"
#include "Engine/Graphics/Assets/Material.h"
#include "Engine/Graphics/Assets/Mesh.h"
#include "Engine/Graphics/Data/ModelNode.h"
#include "Engine/Graphics/Data/Subset.h"
#include "Engine/Graphics/Resources/BufferWriter.h"
#include "Engine/System/Render/Device.h"
#include "Engine/System/Scene/RenderCamera.h"
#include "Transform.h"

// API
#include "Engine/API/MeshManagerAPI.h"
#include "Engine/API/ShaderManagerAPI.h"

namespace DSMath = DirectX::SimpleMath;

namespace Game
{
    namespace Component
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="owner">所属するゲームオブジェクト</param>
        MeshRenderer::MeshRenderer(Game::Object::GameObject& owner) :
            Renderer(owner),
            m_castShadow(true),
            m_receiveShadow(true)
        {}

        /// <summary>
        /// 初期化
        /// </summary>
        void MeshRenderer::OnAwake()
        {
            Renderer::OnAwake();
        }

        /// <summary>
        /// メッシュを描画する
        /// </summary>
        /// <param name="camera">区画の表示判定に使用するカメラ</param>
        void MeshRenderer::Draw(const System::Scene::RenderCamera& camera)
        {
            const DSMath::Vector4 settings(m_receiveShadow ? 1.0f : 0.0f, 0, 0, 0);
            Graphics::Resources::BufferWriter::WriteBuffer("ShadowObjectBuffer", settings);
            // メッシュがなければ描画できない
            if (!m_pMesh || !m_pTransform)
            {
                return;
            }

            // 描画状態のオーバーライドをスコープ内で適用する
            const System::Render::RenderStateScope renderStateScope(m_renderSettings);

#if defined(ENABLE_PROFILER)
            System::Render::GPUProfiler::Scope carPass(System::Debug::Profiler::GPU::Car, m_owner->GetTypeInfo().is_derived_from(::Game::Object::Car::s_typeInfo));
#endif
            BeforeDraw();
            UpdateNodeMatrices();

            const DSMath::Matrix objectWorld = m_pTransform->GetWorldMatrix(false);
            const auto& subsets              = m_pMesh->GetSubsets();

            const auto context                                = System::Render::GetDeviceContext();
            const Graphics::Assets::Material* currentMaterial = nullptr;
            const DSMath::Matrix* currentNode                 = nullptr;
            const auto identity                               = DSMath::Matrix::Identity;
            DSMath::Matrix subsetWorld;

            // --- サブセットごとのワールド行列・マテリアル適用と描画 ---
            for (const auto& subset : subsets)
            {
                // 同じノードが続く場合、ワールド行列と逆行列は設定済み。
                const auto* node =
                    subset.useNodeTransform && subset.nodeIndex < m_nodeGlobalMatrices.size() ? &m_nodeGlobalMatrices[subset.nodeIndex] : &identity;
                if (node != currentNode)
                {
                    currentNode = node;
                    subsetWorld = *node * objectWorld;
                    WriteWorldBuffer(subsetWorld);
                }

                // ノード固有の指定を優先し、連続する同一マテリアルの再設定を省く。
                const Graphics::Assets::Material* material = nullptr;
                if (subset.nodeIndex < m_nodeMaterialOverrides.size())
                {
                    material = m_nodeMaterialOverrides[subset.nodeIndex].get();
                }
                if (!material && subset.materialIndex < m_materials.size())
                {
                    material = m_materials[subset.materialIndex].get();
                }
                if (material && material != currentMaterial)
                {
                    material->Bind();
                    currentMaterial = material;
                }

                const auto draw = [&](unsigned int first, unsigned int count)
                {
                    PROFILE_COUNT(draws++);
                    context->DrawIndexed(count, first, subset.vertexBase);
                };
                if (subset.ranges.empty() || !IsFrustumCullingEnabled())
                {
                    draw(subset.indexBase, subset.indexNum);
                    continue;
                }

                // インデックスが連続する可視区画は1回の描画命令にまとめる。
                unsigned int first = 0;
                unsigned int count = 0;
                for (const auto& range : subset.ranges)
                {
                    DirectX::BoundingBox worldBounds;
                    range.bounds.Transform(worldBounds, subsetWorld);
                    if (camera.Intersects(worldBounds))
                    {
                        if (count == 0)
                        {
                            first = range.indexBase;
                        }
                        count += range.indexNum;
                    }
                    else if (count != 0)
                    {
                        draw(first, count);
                        count = 0;
                    }
                }
                if (count != 0)
                {
                    draw(first, count);
                }
            }
        }

        /// <summary>
        /// ノード名からノードのインデックスを取得する
        /// </summary>
        /// <param name="nodeName">検索するノード名</param>
        /// <returns>見つかったノードのインデックス</returns>
        std::optional<std::size_t> MeshRenderer::FindNodeIndex(std::string_view nodeName) const
        {
            if (!m_pMesh)
            {
                return std::nullopt;
            }

            const auto& nodes = m_pMesh->GetNodes();
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                if (std::string_view(nodes[i].name) == nodeName)
                {
                    return i;
                }
            }

            return std::nullopt;
        }

        /// <summary>
        /// ノード名に一致するすべてのノードのインデックスを取得する
        /// </summary>
        /// <param name="nodeName">検索するノード名</param>
        /// <returns>一致したノードのインデックス一覧</returns>
        std::vector<std::size_t> MeshRenderer::FindNodeIndices(std::string_view nodeName) const
        {
            std::vector<std::size_t> result;

            if (!m_pMesh)
            {
                return result;
            }

            const auto& nodes = m_pMesh->GetNodes();
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                if (std::string_view(nodes[i].name) == nodeName)
                {
                    result.emplace_back(i);
                }
            }

            return result;
        }

        /// <summary>
        /// 全ノードの追加変換を初期状態へ戻す
        /// </summary>
        void MeshRenderer::ResetNodeLocalMatrices()
        {
            for (auto& matrix : m_nodeWorldOverrides)
            {
                matrix.reset();
            }
            std::fill(m_nodeLocalMatrices.begin(), m_nodeLocalMatrices.end(), DSMath::Matrix::Identity);
        }

        /// <summary>
        /// 描画前の共通処理をする内部関数
        /// </summary>
        void MeshRenderer::BeforeDraw()
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            // --- UV行列を定数バッファに書き込む ---
            BufferWriter::WriteBuffer("TextureBuffer", m_uvMatrix);

            // --- ボーン行列を定数バッファに書き込む ---
            if (!m_boneMatrices.empty())
            {
                std::array<DSMath::Matrix, 400> boneMatrix;
                std::copy_n(m_boneMatrices.begin(), (std::min)(m_boneMatrices.size(), boneMatrix.size()), boneMatrix.begin());
                BufferWriter::WriteBuffer("BoneBuffer", boneMatrix);
            }

            // --- メッシュのセット ---
            API::Mesh().Bind(m_pMesh);

            // --- シェーダーのセット ---
            for (const auto& shader : m_shaders)
            {
                if (shader)
                {
                    API::Shader().Bind(shader);
                }
            }
        }

        /// <summary>
        /// ノードの初期ローカル行列と追加ローカル行列から現在グローバル行列を更新する内部関数
        /// </summary>
        void MeshRenderer::UpdateNodeMatrices()
        {
            if (!m_pMesh)
            {
                return;
            }

            const auto& nodes = m_pMesh->GetNodes();
            if (m_nodeLocalMatrices.size() != nodes.size() || m_nodeGlobalMatrices.size() != nodes.size())
            {
                return;
            }

            const auto worldInverse = m_pTransform->GetWorldMatrix(false).Invert();
            // AssimpParserは親ノードを子ノードより先に登録するため、
            // 先頭から順番に計算すれば親の現在グローバル行列を参照できる。
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                const auto& node = nodes[i];

                if (m_nodeWorldOverrides[i])
                {
                    m_nodeGlobalMatrices[i] = *m_nodeWorldOverrides[i] * worldInverse;
                    continue;
                }

                // 追加変換をノード自身のローカル空間で適用した後、
                // モデルファイル内の初期ローカル変換を適用する。
                const DSMath::Matrix currentLocal = m_nodeLocalMatrices[i] * node.initialLocalTransform;

                if (node.parentIndex == Graphics::Data::INVALID_NODE_INDEX)
                {
                    m_nodeGlobalMatrices[i] = currentLocal;
                    continue;
                }

                // 親が配列外、または子より後ろに登録されている場合は、
                // 不正な階層として現在ノードのローカル行列だけを使用する。
                if (node.parentIndex >= nodes.size() || node.parentIndex >= i)
                {
                    m_nodeGlobalMatrices[i] = currentLocal;
                    continue;
                }

                // SimpleMathの行ベクトル方式では、現在ノードのローカル変換の後ろに
                // 親ノードの現在グローバル変換を掛ける。
                m_nodeGlobalMatrices[i] = currentLocal * m_nodeGlobalMatrices[node.parentIndex];
            }
        }

        /// <summary>
        /// 親ノードの初期変換を累積し、指定ノードのモデル空間での初期行列を計算する
        /// </summary>
        /// <param name="nodeIndex">対象ノードのインデックス</param>
        /// <returns>モデル空間での初期行列。メッシュが未設定、またはノードや階層が不正な場合は std::nullopt</returns>
        std::optional<DSMath::Matrix> MeshRenderer::CalculateNodeInitialModelMatrix(std::size_t nodeIndex) const
        {
            if (!m_pMesh)
            {
                return std::nullopt;
            }

            const auto& nodes = m_pMesh->GetNodes();

            if (nodeIndex >= nodes.size())
            {
                return std::nullopt;
            }

            DSMath::Matrix result = DSMath::Matrix::Identity;

            // 親をたどりながらローカル行列をモデル空間へ累積する
            for (std::size_t depth = 0; nodeIndex != Graphics::Data::INVALID_NODE_INDEX; ++depth)
            {
                // 不正な親インデックスと循環参照を検出
                if (nodeIndex >= nodes.size() || depth >= nodes.size())
                {
                    return std::nullopt;
                }

                result *= nodes[nodeIndex].initialLocalTransform;
                nodeIndex = nodes[nodeIndex].parentIndex;
            }

            return result;
        }

        /// <summary>
        /// ノードのローカル空間での境界情報を取得する
        /// </summary>
        /// <param name="nodeIndex">対象ノードのインデックス</param>
        /// <returns>ノードのローカル空間での境界情報。メッシュが未設定、またはノードが不正な場合は std::nullopt</returns>
        std::optional<Game::Math::Bounds> MeshRenderer::ReadNodeLocalBounds(std::size_t nodeIndex) const
        {
            if (!m_pMesh)
            {
                return std::nullopt;
            }

            const auto& nodes = m_pMesh->GetNodes();

            if (nodeIndex >= nodes.size())
            {
                return std::nullopt;
            }

            return nodes[nodeIndex].localBounds;
        }

        /// <summary>
        /// シャドウプロキシ行列を計算する
        /// </summary>
        /// <returns>計算結果のシャドウプロキシ行列</returns>
        DSMath::Matrix MeshRenderer::CalculateShadowProxyMatrix() const
        {
            return DSMath::Matrix::CreateScale(m_localBounds.extents * 2.0f) * DSMath::Matrix::CreateTranslation(m_localBounds.center)
                   * m_pTransform->GetWorldMatrix(false);
        }

        /// <summary>
        /// ワールド行列と逆行列を定数バッファへ書き込む内部関数
        /// </summary>
        /// <param name="world">転置前のワールド行列</param>
        void MeshRenderer::WriteWorldBuffer(const DSMath::Matrix& world) const
        {
            using BufferWriter = Graphics::Resources::BufferWriter;

            const DSMath::Matrix worldInv = world.Invert();
            DSMath::Matrix data[2]        = {
                world.Transpose(),
                worldInv,
            };

            BufferWriter::WriteBuffer("WorldBuffer", data);
        }

        /// <summary>
        /// 設定されたメッシュに応じて内部状態を更新する内部関数
        /// </summary>
        void MeshRenderer::RefreshMeshState()
        {
            m_nodeLocalMatrices.clear();
            m_nodeGlobalMatrices.clear();
            m_nodeWorldOverrides.clear();
            m_nodeMaterialOverrides.clear();

            if (!m_pMesh)
            {
                m_localBounds = Game::Math::Bounds();
                return;
            }

            SetMaterials(m_pMesh->GetMaterials());

            // ノードごとの追加変換は、初期状態では何も適用しない。
            const std::size_t nodeCount = m_pMesh->GetNodes().size();
            m_nodeLocalMatrices.assign(nodeCount, DSMath::Matrix::Identity);
            m_nodeGlobalMatrices.assign(nodeCount, DSMath::Matrix::Identity);
            m_nodeWorldOverrides.resize(nodeCount);
            m_nodeMaterialOverrides.resize(nodeCount);

            // メッシュのローカル空間でのBoundsを保存
            m_localBounds = m_pMesh->GetBounds();
        }
    }  // namespace Component
}  // namespace Game
