//インクルード=================================================
#include "SoundRegistry.h"

// API
#include "Engine/API/AudioManagerAPI.h"

namespace Game
{
    namespace Data
    {
        namespace SoundRegistry
        {
            namespace
            {
                /// <summary>
                /// メニューの移動、決定、キャンセルの操作音を読み込む
                /// </summary>
                void PreloadCommon()
                {
                    auto& audio = API::Audio();
                    audio.PreloadSound("UiMoveSE", "Assets/SE/UiMove.wav", false, 0.62f);
                    audio.PreloadSound("UiConfirmSE", "Assets/SE/UiConfirm.wav", false, 0.68f);
                    audio.PreloadSound("UiBackSE", "Assets/SE/UiBack.wav", false, 0.62f);
                }

                /// <summary>
                /// タイトルと走行シーンで共通の車両音と環境音を読み込む
                /// </summary>
                void PreloadDriving()
                {
                    // 走行ループは無音で登録し、再生中に車速と接地状態に合わせて音量を変える。
                    auto& audio = API::Audio();
                    audio.PreloadSound("EngineIdleSE", "Assets/SE/EngineIdle.wav", true, 0.0f);
                    audio.PreloadSound("EngineDriveSE", "Assets/SE/EngineDrive.wav", true, 0.0f);
                    audio.PreloadSound("SandRollSE", "Assets/SE/SandRoll.wav", true, 0.0f);
                    audio.PreloadSound("WindSpeedSE", "Assets/SE/WindSpeed.wav", true, 0.0f);
                    audio.PreloadSound("LandingSE", "Assets/SE/Landing.wav", false, 0.66f);
                    audio.PreloadSound("SandLaunchSE", "Assets/SE/SandLaunch.wav", false, 0.46f);
                    audio.PreloadSound("DesertWindSE", "Assets/SE/DesertWind.wav", true, 0.21f);
                }

                /// <summary>
                /// フリー走行とタイムアタックに共通する音声を読み込む
                /// </summary>
                void PreloadCourse()
                {
                    PreloadCommon();
                    PreloadDriving();

                    auto& audio = API::Audio();
                    audio.PreloadSound("CountdownSE", "Assets/SE/Countdown.wav", false, 0.48f);
                    audio.PreloadSound("GoSE", "Assets/SE/Go.wav", false, 0.64f);
                }

                /// <summary>
                /// ポーズとフリー走行のパネルを開く音を読み込む
                /// </summary>
                void PreloadPanel()
                {
                    API::Audio().PreloadSound("UiOpenSE", "Assets/SE/UiOpen.wav", false, 0.55f);
                }
            }  // namespace

            /// <summary>
            /// タイトルとステージ選択で使用する音声を読み込む
            /// </summary>
            void PreloadTitle()
            {
                PreloadCommon();
                PreloadDriving();

                auto& audio = API::Audio();
                audio.PreloadSound("TitleBGM", "Assets/BGM/TitleBGM.wav", true, 0.48f);
                audio.PreloadSound("SandSlipSE", "Assets/SE/SandSlip.wav", true, 0.32f);
            }

            /// <summary>
            /// レースの合図とゴール後のリザルトを含む音声を読み込む
            /// </summary>
            void PreloadTimeAttack()
            {
                PreloadCourse();

                auto& audio = API::Audio();
                audio.PreloadSound("StageBGM", "Assets/BGM/StageBGM.wav", true, 0.60f);
                audio.PreloadSound("ResultBGM", "Assets/BGM/ResultBGM.wav", true, 0.50f);
                audio.PreloadSound("CheckpointSE", "Assets/SE/Checkpoint.wav", false, 0.68f);
                audio.PreloadSound("FinishSE", "Assets/SE/Finish.wav", false, 0.58f);
                audio.PreloadSound("NewRecordSE", "Assets/SE/NewRecord.wav", false, 1.00f);
            }

            /// <summary>
            /// フリー走行のBGMとサスペンション調整の操作音を読み込む
            /// </summary>
            void PreloadFreeRun()
            {
                PreloadCourse();
                PreloadPanel();

                auto& audio = API::Audio();
                audio.PreloadSound("FreeRunBGM", "Assets/BGM/FreeRunBGM.wav", true, 0.64f);
                audio.PreloadSound("PresetSuccessSE", "Assets/SE/PresetSuccess.wav", false, 0.60f);
                audio.PreloadSound("UiErrorSE", "Assets/SE/UiError.wav", false, 0.64f);
                audio.PreloadSound("UiTickSE", "Assets/SE/UiTick.wav", false, 0.44f);
            }

            /// <summary>
            /// ポーズ中の操作音を読み込む。再生中のBGMと環境音は走行シーンのものを使う
            /// </summary>
            void PreloadPause()
            {
                PreloadCommon();
                PreloadPanel();
            }
        }  // namespace SoundRegistry
    }  // namespace Data
}  // namespace Game
