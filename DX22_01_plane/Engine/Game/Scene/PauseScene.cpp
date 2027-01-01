//インクルード=================================================
#include "PauseScene.h"

#include <stdexcept>

#include "Engine/Game/Component/CarAudio.h"
#include "Engine/Game/Data/SoundRegistry.h"
#include "Engine/Game/Object/PausePanel.h"
#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"
#include "TimeAttackScene.h"

// API
#include "Engine/API/AudioManagerAPI.h"
#include "Engine/API/SceneManagerAPI.h"

REGISTER_SCENE(Game::Scene::PauseScene);

namespace Game
{
    namespace Scene
    {
        namespace
        {
            constexpr float PAUSE_VOLUME_SCALE = 0.5f;
            constexpr float BGM_FADE_SECONDS   = 1.0f;
        }  // namespace

        /// <summary>
        /// シーンの名前を初期化する
        /// </summary>
        PauseScene::PauseScene() :
            GameScene(PAUSE_SCENE)
        {}

        /// <summary>
        /// ポーズメニューの操作音を事前に読み込む
        /// </summary>
        /// <returns>音声が利用できない場合もポーズ操作を有効にするためtrue</returns>
        bool PauseScene::OnLoadAsync()
        {
            Data::SoundRegistry::PreloadPause();
            return true;
        }

        /// <summary>
        /// リトライ先を記録し、ステージBGMと環境音を半分の音量で再生し続ける
        /// </summary>
        void PauseScene::OnInitialize()
        {
            API::Scene().ForEachScene(
                [this](const System::Scene::Scene& scene)
                {
                    if (scene.GetTypeInfo().is_derived_from(TimeAttackScene::s_typeInfo) && static_cast<const TimeAttackScene&>(scene).IsRunning())
                    {
                        m_stageName = scene.GetName();
                    }
                });

            // 非同期の追加を待つ間にゴールした場合は、そのままゴール演出へ進める。
            if (m_stageName.empty())
            {
                API::Scene().RemoveScene();
                return;
            }

            m_panel = AddGameObject<Object::PausePanel>("PausePanel", Core::Layer::UI);
            if (!m_panel)
            {
                throw std::runtime_error("Failed to initialize pause panel");
            }
            m_stageVolume = API::Audio().GetVolume("StageBGM");
            m_windVolume  = API::Audio().GetVolume("DesertWindSE");
            API::Audio().SetVolume("StageBGM", m_stageVolume * PAUSE_VOLUME_SCALE);
            API::Audio().SetVolume("DesertWindSE", m_windVolume * PAUSE_VOLUME_SCALE);

            // 走行音を止め、再開後の固定更新で車速と接地状態に合わせて戻す。
            Component::CarAudio::MuteDrivingSounds();
            API::Audio().Play("UiOpenSE");
        }

        /// <summary>
        /// 再開時と次のステージで使用する個別音量を元に戻す
        /// </summary>
        void PauseScene::OnFinalize()
        {
            if (m_panel)
            {
                API::Audio().SetVolume("StageBGM", m_stageVolume);
                API::Audio().SetVolume("DesertWindSE", m_windVolume);
            }
        }

        /// <summary>
        /// キャンセル時はポーズだけを外し、遷移時は走行を停止したままロードする
        /// </summary>
        void PauseScene::OnUpdate()
        {
            if (!m_panel || API::Scene().GetTransitionLoadHandle().pStatus)
            {
                return;
            }

            // ロードに失敗してポーズに戻った場合は、半分の音量で再生し直す。
            if (m_fading)
            {
                API::Audio().Play("StageBGM");
                API::Audio().Play("DesertWindSE");
                m_fading = false;
            }

            using Action      = Object::PausePanel::Action;
            const auto action = m_panel->ConsumeAction();
            if (action == Action::None)
            {
                return;
            }
            if (action == Action::Close)
            {
                API::Audio().Play("UiBackSE");
                API::Scene().RemoveScene();
                return;
            }

            const std::string_view destination = action == Action::Retry ? std::string_view(m_stageName) : TITLE_SCENE;
            const auto load                    = API::Scene().LoadScene(destination, {LOAD_SCENE});
            if (load.Get() != System::Scene::SceneLoadStatus::Failed)
            {
                API::Audio().Play("UiConfirmSE");
                API::Audio().FadeOut("StageBGM", BGM_FADE_SECONDS);
                API::Audio().FadeOut("DesertWindSE", BGM_FADE_SECONDS);
                m_fading = true;
            }
        }
    }  // namespace Scene
}  // namespace Game
