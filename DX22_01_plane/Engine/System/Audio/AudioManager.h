#pragma once

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include <wrl/client.h>
#include <xaudio2.h>

#include "Engine/Common/Singleton.h"

using Microsoft::WRL::ComPtr;

namespace System
{
    namespace Audio
    {
        /// <summary>
        /// 音声出力を管理するクラス
        /// </summary>
        class AudioManager : public Common::Singleton<AudioManager>
        {
            friend class Common::Singleton<AudioManager>;

        public:
            // 初期化・終了
            HRESULT OnAwake();
            void OnDispose();

            // 更新
            void Update(float dt);

            // 音声の事前読み込み（ソースボイスは初回再生時に作成する）
            void PreloadSound(const std::string& key, const std::string& filename, bool isLoop = false, float volume = 1.0f);

            // 音声の同期読み込み（メインスレッド専用）
            void LoadSound(const std::string& key, const std::string& filename, bool isLoop = false, float volume = 1.0f);

            // 再生制御
            void Play(const std::string& key);
            void Stop(const std::string& key);
            void StopAll();  // 全停止
            void Resume(const std::string& key);

            // アプリケーションの一時停止・復帰
            void Suspend();
            void Resume();

            // フェードアウト関数
            void FadeOutMaster(float time);
            void FadeOut(const std::string& key, float time);

        public:
            // --- ゲッター　---

            [[nodiscard]] float GetVolume(const std::string& key) const;

            // --- セッター ---

            void SetMasterVolume(float volume);
            void SetVolume(const std::string& key, float volume);

            void SetFrequencyRatio(const std::string& key, float ratio);

        private:
            // 1つのサウンドに関連するデータをすべてまとめた構造体
            struct SoundData
            {
                // XAudio2 関連
                WAVEFORMATEXTENSIBLE format {};
                IXAudio2SourceVoice* pSourceVoice = nullptr;
                std::vector<BYTE> dsBuffer;
                XAUDIO2_BUFFER xaBuffer = {};

                // 音量・フェード関連
                float volume         = 1.0f;  // 個別音量
                float frequencyRatio = 1.0f;  // 初回再生前に設定した再生速度も保持する

                // フェード用ステート
                bool isFading         = false;
                float fadeStartVolume = 1.0f;
                float fadeTimer       = 0.0f;
                float fadeDuration    = 0.0f;
            };

            // フェードアウト処理用の構造体（マスター用）
            struct MasterFadeState
            {
                bool isFading;
                float startVolume;
                float timer;
                float duration;
            };

        private:
            // ワーカーによる波形の追加とメインスレッドによる再生・更新を同期する。
            mutable std::mutex m_soundMutex;
            std::unordered_map<std::string, SoundData> m_soundMap;

            // XAudio2 関連
            ComPtr<IXAudio2> m_pXAudio2;
            IXAudio2MasteringVoice* m_pMasteringVoice;

            // マスター音量・フェード管理
            float m_masterVolume;
            MasterFadeState m_masterFade {};

        private:
            AudioManager();
            ~AudioManager() = default;

            // 内部ヘルパー関数
            [[nodiscard]] bool EnsureSourceVoice(SoundData& data);
            void SetVolumeInternal(SoundData& data, float volume);
            void StopInternal(SoundData& data);
        };
    }  // namespace Audio
}  // namespace System
