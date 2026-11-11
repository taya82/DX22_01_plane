//インクルード=================================================
#include "Scene.h"

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

#include "engine/system/debug/Logger.h"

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
        /// メンバ変数の初期化
        /// </summary>
        /// <param name="name">シーンの名前</param>
        Scene::Scene(std::string_view name) :
            m_name(name),
            m_isClosing(false)
        {}

        /// <summary>
        /// オブジェクトの確認とデバック関数の登録解除
        /// </summary>
        Scene::~Scene()
        {
            Close();
            // 所属ObjectはSceneより先に破棄、または登録解除する。
            assert(m_objectsByID.empty() && "Objects must be detached before their scene is destroyed");
        }

        /// <summary>
        /// メインスレッドで共通パネルを登録する
        /// </summary>
        void Scene::Initialize()
        {
#ifdef _DEBUG
            // 登録キーはインスタンスごとに分け、表示先のウィンドウ名とは独立させる。
            m_debugObjectsName =
                "SceneObjects/" + GetName() + "/" + std::to_string(reinterpret_cast<std::uintptr_t>(this));
            System::UI::RegisterPanel(m_debugObjectsName,
                                      [this]()
                                      {
                                          // スタックに追加済みのシーンだけを表示する。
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
        /// メインスレッドで共通パネルを解除する
        /// </summary>
        void Scene::Finalize()
        {
#ifdef _DEBUG
            UnregisterDebugPanel();
#endif
        }

        /// <summary>
        /// オブジェクトをシーンに登録する
        /// </summary>
        /// <param name="target">登録するオブジェクト</param>
        /// <returns>登録可能ならtrue、終了中ならfalse</returns>
        bool Scene::Register(Object::Object& target)
        {
            if (m_isClosing)
            {
                Debug::Logger::Error("Cannot register an object in a closing scene");
                return false;
            }

            m_objectsByID.emplace(target.GetId(), &target);

            return true;
        }

        /// <summary>
        /// オブジェクトをシーンから登録解除する
        /// </summary>
        /// <param name="target">登録解除するオブジェクト</param>
        void Scene::Unregister(Object::Object& target)
        {
            m_objectsByID.erase(target.GetId());
        }

        /// <summary>
        /// 生成待ちを含む所属オブジェクトを破棄する
        /// </summary>
        void Scene::Close()
        {
#ifdef _DEBUG
            // 未初期化のシーンの破棄ではUIの共有状態に触れない。
            UnregisterDebugPanel();
#endif
            if (m_isClosing)
            {
                return;
            }

            m_isClosing = true;

            // 一覧は破棄に伴い更新されるため、先に全対象の破棄を予約する。
            for (const auto& [id, object] : m_objectsByID)
            {
                Object::Object::Destroy(object);
            }

            ProcessPendingDestroy();
            m_pendingDestroy.clear();
        }

        /// <summary>
        /// オブジェクトの破棄を予約する
        /// </summary>
        /// <param name="id">破棄するオブジェクトのID</param>
        void Scene::ReserveDestroy(Object::Object::ID id)
        {
            m_pendingDestroy.emplace_back(id);
        }

        /// <summary>
        /// 予約されたオブジェクトの破棄を処理する
        /// </summary>
        void Scene::ProcessPendingDestroy()
        {
            // 終了処理中の追加予約は次回へ回す。終了処理は例外を投げない前提。
            std::vector<Object::Object::ID> ids(m_pendingDestroy.begin(), m_pendingDestroy.end());
            m_pendingDestroy.clear();

            // 生成順に処理し、同じバッチの所有者をComponentより先に破棄する。
            std::sort(ids.begin(), ids.end());
            for (auto id : ids)
            {
                auto object = Object::Object::FindByID(id);
                if (!object || !object->IsPendingDestroy())
                {
                    continue;
                }

                Object::Object::DestroyNow(object);
            }
        }

#ifdef _DEBUG
        /// <summary>
        /// デバッグパネルを登録解除する
        /// </summary>
        void Scene::UnregisterDebugPanel()
        {
            if (!m_debugObjectsName.empty())
            {
                System::UI::UnregisterPanel(m_debugObjectsName);
                m_debugObjectsName.clear();
            }
        }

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

            const auto& objects = GetObjects();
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

                for (const auto& [objectID, object] : objects)
                {
                    const auto id         = std::to_string(objectID);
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
