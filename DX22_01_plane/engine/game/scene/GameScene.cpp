//インクルード=================================================
#include "GameScene.h"

#include <external/ImGui/imgui.h>
#include <external/magic_enum/magic_enum.h>

#include "engine/game/component/Transform.h"
#include "engine/game/object/GameObject.h"
#include "engine/system/ui/Renderer.h"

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
            OnInitialize();

#ifdef _DEBUG
            m_debugName = GetName() + " Hierarchy";
            System::UI::RegisterPanel(m_debugName,
                                      [this]()
                                      {
                                          DebugDrawHierarchy();
                                      });
#endif
            Scene::Initialize();
        }

        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void GameScene::Finalize()
        {
            Scene::Finalize();

#ifdef _DEBUG
            System::UI::UnregisterPanel(m_debugName);
#endif

            OnFinalize();

            m_container.Clear();
        }

        /// <summary>
        /// シーン内の固定更新処理を呼び出す
        /// </summary>
        void GameScene::FixedUpdate()
        {
            const ObjectArrays& objects = m_container.GetLayerArrays();
            for (const auto& vec : objects)
            {
                for (auto id : vec)
                {
                    auto obj = Object::GameObject::FindByID<Object::GameObject>(id);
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
                for (auto id : vec)
                {
                    auto obj = Object::GameObject::FindByID<Object::GameObject>(id);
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
                for (auto id : vec)
                {
                    auto obj = Object::GameObject::FindByID<Object::GameObject>(id);
                    if (obj && obj->IsExistence() && obj->IsActive())
                    {
                        obj->LateUpdate();
                    }
                }
            }
            // 一覧の走査後に、追加待ちと破棄済みIDの整理を反映する。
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
            if (!ImGui::Begin("Hierarchy"))
            {
                ImGui::End();
                return;
            }
            ImGui::PushID(this);

            ImGui::Text("Scene: %s", GetName().c_str());
            ImGui::Separator();

            if (ImGui::BeginTable("ObjectsTable",
                                  6,
                                  ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable
                                      | ImGuiTableFlags_ScrollY,
                                  ImVec2(0.0f, 240.0f)))
            {
                // ヘッダーの設定
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed, 50.0f);
                ImGui::TableSetupColumn("Position (X,Y,Z)", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableSetupColumn("Rotation (X,Y,Z)", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableSetupColumn("Scale (X,Y,Z)", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableHeadersRow();

                const auto& layerArrays = m_container.GetLayerArrays();
                for (const auto& vec : layerArrays)
                {
                    for (auto id : vec)
                    {
                        auto obj = Object::GameObject::FindByID<Object::GameObject>(id);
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
                        const auto rowID        = std::to_string(obj->GetId());
                        ImGui::PushID(rowID.c_str());
                        if (ImGui::Selectable(name.empty() ? "(No Name)" : name.c_str(),
                                              m_debugSelectedObjectID == obj->GetId(),
                                              ImGuiSelectableFlags_SpanAllColumns))
                        {
                            m_debugSelectedObjectID = obj->GetId();
                        }
                        ImGui::PopID();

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

            // ポインタをフレーム間で保持せず、現在のコンテナからIDで選択対象を探す。
            my::observer_ptr<Object::GameObject> selected;
            for (const auto& objects : m_container.GetLayerArrays())
            {
                for (auto id : objects)
                {
                    auto object = Object::GameObject::FindByID<Object::GameObject>(id);
                    if (object && object->IsExistence() && object->GetId() == m_debugSelectedObjectID)
                    {
                        selected = object.get();
                        break;
                    }
                }
                if (selected)
                {
                    break;
                }
            }

            ImGui::Separator();
            if (!selected)
            {
                m_debugSelectedObjectID = Object::GameObject::INVALID_ID;
                ImGui::TextDisabled("Select a GameObject to inspect its components.");
            }
            else
            {
                ImGui::Text("Selected: %s (#%llu)",
                            selected->GetName().empty() ? "(No Name)" : selected->GetName().c_str(),
                            static_cast<unsigned long long>(selected->GetId()));
                const auto components = selected->FindComponents<Component::Component>();
                ImGui::Text("Components: %zu", components.size());
                if (components.empty())
                {
                    ImGui::TextDisabled("No components attached.");
                }
                else if (ImGui::BeginTable("ComponentsTable",
                                           4,
                                           ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable))
                {
                    ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 65.0f);
                    ImGui::TableSetupColumn("Class");
                    ImGui::TableSetupColumn("Name");
                    ImGui::TableSetupColumn("State");
                    ImGui::TableHeadersRow();
                    for (auto component : components)
                    {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("%llu", static_cast<unsigned long long>(component->GetId()));
                        ImGui::TableSetColumnIndex(1);
                        const auto typeName = component->GetTypeName();
                        ImGui::TextUnformatted(typeName.data(), typeName.data() + typeName.size());
                        ImGui::TableSetColumnIndex(2);
                        ImGui::TextUnformatted(component->GetName().empty() ? "(No Name)"
                                                                            : component->GetName().c_str());
                        ImGui::TableSetColumnIndex(3);
                        ImGui::TextUnformatted(!component->IsExistence()          ? "Pending deletion"
                                               : component->IsActiveInHierarchy() ? "Active"
                                                                                  : "Inactive");
                    }
                    ImGui::EndTable();
                }
            }
            ImGui::PopID();
            ImGui::End();
        }
#endif
    }  // namespace Scene
}  // namespace Game
