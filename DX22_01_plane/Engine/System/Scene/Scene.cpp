//インクルード=================================================
#include "Scene.h"

#include <algorithm>
#include <cassert>

#include "engine/system/object/Object.h"

#ifdef _DEBUG
    #include <cstdint>
    #include <external/ImGui/imgui.h>

    #include "engine/api/SceneManagerAPI.h"
    #include "engine/system/ui/Renderer.h"
#endif

namespace System
{
    namespace Scene
    {
        /// <summary>
        /// デバック関数の登録を行うコンストラクタ
        /// </summary>
        /// <param name="name">シーンの名前</param>
        Scene::Scene(std::string_view name) :
            m_name(name)
        {
#ifdef _DEBUG
            // 登録キーはインスタンスごとに分け、表示先のウィンドウ名とは独立させる。
            m_debugObjectsName =
                "SceneObjects/" + GetName() + "/" + std::to_string(reinterpret_cast<std::uintptr_t>(this));
            System::UI::RegisterPanel(m_debugObjectsName,
                                      [this]()
                                      {
                                          // 非同期で構築中のSceneは表示しない。巡回中は寿命も保護される。
                                          API::Scene().ForEachScene(
                                              [this](const Scene& scene)
                                              {
                                                  if (&scene == this)
                                                  {
                                                      DebugDrawObjects();
                                                  }
                                              });
                                      });
#endif
        }

        /// <summary>
        /// オブジェクトの確認とデバック関数の登録解除
        /// </summary>
        Scene::~Scene()
        {
#ifdef _DEBUG
            System::UI::UnregisterPanel(m_debugObjectsName);
#endif
            // 所属ObjectはSceneより先に破棄、または登録解除する。
            assert(m_objects.empty() && "Objects must be detached before their scene is destroyed");
        }

        /// <summary>
        /// オブジェクトをシーンに登録する
        /// </summary>
        /// <param name="target">登録するオブジェクト</param>
        void Scene::Register(Object::Object& target)
        {
            if (std::find(m_objects.begin(), m_objects.end(), &target) == m_objects.end())
            {
                m_objects.emplace_back(&target);
            }
        }

        /// <summary>
        /// オブジェクトをシーンから登録解除する
        /// </summary>
        /// <param name="target">登録解除するオブジェクト</param>
        void Scene::Unregister(Object::Object& target)
        {
            std::erase(m_objects, &target);
        }

#ifdef _DEBUG
        /// <summary>
        /// Sceneに登録されたObjectの共通情報を表示する。
        /// </summary>
        void Scene::DebugDrawObjects()
        {
            ImGui::SetNextWindowSize(ImVec2(580.0f, 420.0f), ImGuiCond_FirstUseEver);
            // 全シーンの内容を、配置を保存できる共通の固定IDへ追記する。
            if (!ImGui::Begin("Scene Objects"))
            {
                ImGui::End();
                return;
            }
            ImGui::PushID(this);

            const auto objects = GetObjects();
            ImGui::Text("Scene: %s | Registered: %zu", GetName().c_str(), objects.size());
            ImGui::InputTextWithHint("Search", "Name / ID / Class", m_debugObjectFilter, sizeof(m_debugObjectFilter));
            const ImGuiTextFilter filter(m_debugObjectFilter);
            ImGui::TextDisabled("Read only. All registered objects.");

            size_t visible = 0;
            if (ImGui::BeginTable("RegisteredObjects",
                                  3,
                                  ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable
                                      | ImGuiTableFlags_ScrollY,
                                  ImVec2(0.0f, 240.0f)))
            {
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 65.0f);
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("Class");
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableHeadersRow();

                for (auto object : objects)
                {
                    const auto id         = std::to_string(object->GetId());
                    const auto typeName   = object->GetTypeName();
                    const auto searchable = id + " " + object->GetName() + " " + std::string(typeName);
                    if (!filter.PassFilter(searchable.c_str()))
                    {
                        continue;
                    }
                    ++visible;

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextUnformatted(id.c_str());
                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted(object->GetName().empty() ? "(No Name)" : object->GetName().c_str());
                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(typeName.data(), typeName.data() + typeName.size());
                }
                ImGui::EndTable();
            }
            ImGui::Text("Shown: %zu / %zu", visible, objects.size());
            ImGui::Separator();
            ImGui::PopID();
            ImGui::End();
        }

#endif
    }  // namespace Scene
}  // namespace System
