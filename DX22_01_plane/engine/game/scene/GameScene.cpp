//インクルード=================================================
#include "GameScene.h"

#include <external/ImGui/imgui.h>
#include <external/magic_enum/magic_enum.h>

#include "engine/game/component/PerspectiveCamera.h"
#include "engine/game/component/Transform.h"
#include "engine/game/object/DefaultCamera.h"
#include "engine/game/object/GameObject.h"
#include "engine/system/debug/DebugUI.h"

using GameObjectContainer = Game::Object::GameObjectContainer;
using ObjectArrays        = GameObjectContainer::ObjectArrays;

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンの名前を初期化
        /// </summary>
        /// <param name="name">シーンの名前</param>
        GameScene::GameScene(std::string_view name) :
            Scene(name)
        {}

        /// <summary>
        /// コンテナと各種オブジェクトの初期化
        /// </summary>
        void GameScene::Initialize()
        {
            my::observer_ptr<Object::DefaultCamera> cam =
                m_container.AddGameObject<Object::DefaultCamera>("DefaultCamera", Core::Layer::SYSTEM, this);
            if (cam)
            {
                cam->Initialize();
                cam->Activation();
                m_cameras["default"] = cam->FindComponent<Component::PerspectiveCamera>();
            }

            OnInitialize();

#ifdef _DEBUG
            m_debugName = GetName() + " Hierarchy";
            System::Debug::DebugUI::RegisterDebugFunction(m_debugName,
                                                          [this]()
                                                          {
                                                              DebugDrawHierarchy();
                                                          });
#endif
        }

        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void GameScene::Finalize()
        {
#ifdef _DEBUG
            System::Debug::DebugUI::UnregisterDebugFunction(m_debugName);
#endif

            OnFinalize();

            m_container.Clear();
            m_cameras.clear();
        }

        /// <summary>
        /// シーン内の固定更新処理を呼び出す
        /// </summary>
        void GameScene::FixedUpdate()
        {
            const ObjectArrays& objects = m_container.GetLayerArrays();
            for (const auto& vec : objects)
            {
                for (const auto& obj : vec)
                {
                    if (obj && obj->IsExistence() && obj->IsActive())
                    {
                        obj->FixedUpdate();
                    }
                }
            }
        }

        /// <summary>
        /// シーン内の更新処理を呼び出す
        /// </summary>
        void GameScene::Update()
        {
            OnUpdate();

            const ObjectArrays& objects = m_container.GetLayerArrays();
            for (const auto& vec : objects)
            {
                for (const auto& obj : vec)
                {
                    if (obj && obj->IsExistence() && obj->IsActive())
                    {
                        obj->Update();
                    }
                }
            }
        }

        /// <summary>
        /// シーン内の後更新処理を呼び出す
        /// </summary>
        void GameScene::LateUpdate()
        {
            const ObjectArrays& objects = m_container.GetLayerArrays();
            for (const auto& vec : objects)
            {
                for (const auto& obj : vec)
                {
                    if (obj && obj->IsExistence() && obj->IsActive())
                    {
                        obj->LateUpdate();
                    }
                }
            }
        }

        /// <summary>
        /// <para>遅延生成や削除予約をシーン内コンテナへ反映する</para>
        /// <para>デフォルトのカメラを適応する</para>
        /// </summary>
        void GameScene::Refresh()
        {
            m_container.Refresh();
        }

        /// <summary>
        /// シーンの再開処理
        /// </summary>
        void GameScene::Resume()
        {
            OnResume();
        }

#ifdef _DEBUG
        /// <summary>
        /// 現在のシーンに存在するゲームオブジェクトのリストをImGuiで表示する
        /// </summary>
        void GameScene::DebugDrawHierarchy()
        {
            ImGui::Begin("Hierarchy");

            ImGui::Text("Scene: %s", GetName().c_str());
            ImGui::Separator();

            if (ImGui::BeginTable("ObjectsTable",
                                  6,
                                  ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable))
            {
                // ヘッダーの設定
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed, 50.0f);
                ImGui::TableSetupColumn("Position (X,Y,Z)", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableSetupColumn("Rotation (X,Y,Z)", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableSetupColumn("Scale (X,Y,Z)", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableHeadersRow();

                const auto& layerArrays = m_container.GetLayerArrays();
                for (const auto& vec : layerArrays)
                {
                    for (const auto& obj : vec)
                    {
                        if (!obj || !obj->IsExistence())
                        {
                            continue;
                        }

                        ImGui::TableNextRow();

                        // 1列目：ID
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("%llu", static_cast<unsigned long long>(obj->GetId()));

                        // 2列目：名前
                        ImGui::TableSetColumnIndex(1);
                        const std::string& name = obj->GetName();
                        if (name.empty())
                        {
                            ImGui::TextDisabled("(No Name)");
                        }
                        else
                        {
                            ImGui::Text("%s", name.c_str());
                        }

                        // 3列目：レイヤー
                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("%s", magic_enum::enum_name(obj->GetLayer()).data());

                        auto trans = obj->GetTransform();
                        if (trans)
                        {
                            // 4列目：位置 (Position)
                            ImGui::TableSetColumnIndex(3);
                            auto pos = trans->GetPosition();
                            ImGui::Text("%.1f, %.1f, %.1f", pos.x, pos.y, pos.z);

                            // 5列目：ローテーション (Rotation) - 度数法
                            ImGui::TableSetColumnIndex(4);
                            auto rot = trans->GetRotation();
                            ImGui::Text("%.1f, %.1f, %.1f", rot.x, rot.y, rot.z);

                            // 6列目：サイズ (Scale)
                            ImGui::TableSetColumnIndex(5);
                            auto scl = trans->GetScale();
                            ImGui::Text("%.1f, %.1f, %.1f", scl.x, scl.y, scl.z);
                        }
                        else
                        {
                            ImGui::TableSetColumnIndex(3);
                            ImGui::TextDisabled("-");
                            ImGui::TableSetColumnIndex(4);
                            ImGui::TextDisabled("-");
                            ImGui::TableSetColumnIndex(5);
                            ImGui::TextDisabled("-");
                        }
                    }
                }

                ImGui::EndTable();
            }

            ImGui::End();
        }
#endif
    }  // namespace Scene
}  // namespace Game
