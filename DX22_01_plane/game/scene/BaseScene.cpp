//インクルード=================================================
#include "BaseScene.h"

#include "SceneCameras.h"
#include "SceneObjects.h"
#include "System/Debug/DebugUI.h"
#include "game/component/DefaultCamera.h"
#include "game/component/Transform.h"
#include "game/object/GameObject.h"
#include "utility/imgui/imgui.h"
#include "utility/magic_enum/magic_enum.h"

using GameObject          = Game::Object::GameObject;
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
        BaseScene::BaseScene(std::string_view name) :
            m_name(name)
        {}

        /// <summary>
        /// コンテナと各種オブジェクトの初期化
        /// </summary>
        void BaseScene::Initialize()
        {
            SceneObjects::Bind(m_name, m_container);
            SceneCameras::Bind(m_name, m_cameras);

            // デフォルトのカメラを生成する
            my::observer_ptr<GameObject> mainCam = m_container.AddGameObject<GameObject>("DefaultCamera", Core::Layer::SYSTEM);
            if (mainCam)
            {
                mainCam->Initialize();
                mainCam->Activation();
                m_cameras["Default"] = mainCam->AddComponent<Component::DefaultCamera>();
            }

            System::Debug::DebugUI::SetCamera(m_cameras["Default"]);

            std::string debugName = m_name + " Hierarchy";
            System::Debug::DebugUI::RegistDebugFunction(debugName,
                                                [this]()
                                                {
                                                    DebugDrawHierarchy();
                                                });

            OnInitialize();
        }

        /// <summary>
        /// コンテナの後片付け
        /// </summary>
        void BaseScene::Finalize()
        {
            OnFinalize();

            SceneCameras::Unbind(m_name, m_cameras);
            SceneObjects::Unbind(m_name, m_container);

            m_container.Clear();
            m_cameras.clear();

            std::string debugName = m_name + " Hierarchy";
            System::Debug::DebugUI::UnregistDebugFunction(debugName);
        }

        /// <summary>
        /// シーン内の更新処理を呼び出す
        /// </summary>
        /// <param name="fixedUpdateCount">このフレームで実行する固定更新の回数</param>
        void BaseScene::Update(int fixedUpdateCount)
        {
            // シーン内の全てのオブジェクトに対して、存在していてアクティブなものだけ更新するラムダ関数
            auto updateActiveObjects = [this](const auto& updateObject)
            {
                for (const auto& vec : m_container.layerArrays())
                {
                    for (const auto& obj : vec)
                    {
                        // オブジェクトが存在していてアクティブなものだけ更新する
                        if (obj && obj->IsExistence() && obj->IsActive())
                        {
                            updateObject(*obj);
                        }
                    }
                }
            };

            // --- 固定更新の呼び出し ---

            for (int i = 0; i < fixedUpdateCount; ++i)
            {
                updateActiveObjects(
                    [](auto& obj)
                    {
                        obj.FixedUpdate();
                    });
            }

            // --- 更新の呼び出し ---

            OnUpdate();
            updateActiveObjects(
                [](auto& obj)
                {
                    obj.Update();
                });

            // --- 後更新の呼び出し ---

            updateActiveObjects(
                [](auto& obj)
                {
                    obj.LateUpdate();
                });

            // --- コンテナの更新 ---

            m_container.Refresh();
        }

        /// <summary>
        /// シーンの再開処理
        /// </summary>
        void BaseScene::Resume()
        {
            OnResume();
        }

        /// <summary>
        /// 現在のシーンに存在するゲームオブジェクトのリストをImGuiで表示する
        /// </summary>
        void BaseScene::DebugDrawHierarchy()
        {
            ImGui::Begin("Hierarchy");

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

                const auto& layerArrays = m_container.layerArrays();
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
                        ImGui::Text("%llu", static_cast<unsigned long long>(obj->id()));

                        // 2列目：名前
                        ImGui::TableSetColumnIndex(1);
                        const std::string& name = obj->name();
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
                        ImGui::Text("%s", magic_enum::enum_name(obj->layer()).data());

                        auto trans = obj->transform();
                        if (trans)
                        {
                            // 4列目：位置 (Position)
                            ImGui::TableSetColumnIndex(3);
                            auto pos = trans->position();
                            ImGui::Text("%.1f, %.1f, %.1f", pos.x, pos.y, pos.z);

                            // 5列目：ローテーション (Rotation) - 度数法
                            ImGui::TableSetColumnIndex(4);
                            auto rot = trans->rotation();
                            ImGui::Text("%.1f, %.1f, %.1f", rot.x, rot.y, rot.z);

                            // 6列目：サイズ (Scale)
                            ImGui::TableSetColumnIndex(5);
                            auto scl = trans->scale();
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
    }  // namespace Scene
}  // namespace Game