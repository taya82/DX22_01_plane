//インクルード=================================================
#include "AudioManager.h"

#include <algorithm>
#include <fstream>
#include <utility>

#include "Engine/System/Debug/Logger.h"

#ifdef _XBOX  //Big-Endian
    #define fourccRIFF 'RIFF'
    #define fourccDATA 'data'
    #define fourccFMT  'fmt '
    #define fourccWAVE 'WAVE'
    #define fourccXWMA 'XWMA'
    #define fourccDPDS 'dpds'
#endif
#ifndef _XBOX  //Little-Endian
    #define fourccRIFF 'FFIR'
    #define fourccDATA 'atad'
    #define fourccFMT  ' tmf'
    #define fourccWAVE 'EVAW'
    #define fourccXWMA 'AMWX'
    #define fourccDPDS 'sdpd'
#endif

namespace System
{
    namespace Audio
    {
        namespace
        {
            /// <summary>
            /// WAVファイルの形式と波形データを読み込む。音声出力にはアクセスしない。
            /// </summary>
            /// <param name="filename">読み込むファイル名</param>
            /// <param name="format">音声形式の出力先</param>
            /// <param name="samples">波形データの出力先</param>
            /// <returns>形式と波形データの両方を読み込めたかどうか</returns>
            [[nodiscard]] bool ReadWaveFile(const std::string& filename, WAVEFORMATEXTENSIBLE& format, std::vector<BYTE>& samples)
            {
                std::ifstream file(filename, std::ios::binary | std::ios::ate);
                const std::streamoff fileSize = file.tellg();
                if (fileSize < 12)
                {
                    return false;
                }

                file.seekg(0);
                const auto read = [&file](void* data, DWORD size)
                {
                    return static_cast<bool>(file.read(static_cast<char*>(data), size));
                };

                DWORD riff;
                DWORD riffSize;
                DWORD fileType;
                if (!read(&riff, sizeof(riff)) || riff != fourccRIFF || !read(&riffSize, sizeof(riffSize)) || riffSize < 4 || riffSize > fileSize - 8
                    || !read(&fileType, sizeof(fileType)) || fileType != fourccWAVE)
                {
                    return false;
                }

                // RIFFの先頭4バイトはファイル形式。各チャンクの末尾は偶数バイト境界に揃える。
                DWORD remaining = riffSize - 4;
                bool hasFormat  = false;
                while (remaining >= 8)
                {
                    DWORD type;
                    DWORD size;
                    remaining -= 8;
                    if (!read(&type, sizeof(type)) || !read(&size, sizeof(size)) || size > remaining)
                    {
                        return false;
                    }

                    if (type == fourccFMT && !hasFormat)
                    {
                        // PCMでは拡張サイズを含まない16バイトの形式も使用される。
                        if (size < 16 || size > sizeof(format) || !read(&format, size))
                        {
                            return false;
                        }
                        if (size != 16 && size < sizeof(WAVEFORMATEX) + format.Format.cbSize)
                        {
                            return false;
                        }
                        hasFormat = true;
                    }
                    else if (type == fourccDATA && samples.empty())
                    {
                        if (size == 0 || size > XAUDIO2_MAX_BUFFER_BYTES)
                        {
                            return false;
                        }
                        samples.resize(size);
                        if (!read(samples.data(), size))
                        {
                            return false;
                        }
                    }
                    else
                    {
                        file.seekg(size, std::ios::cur);
                    }

                    if (hasFormat && !samples.empty())
                    {
                        return true;
                    }

                    remaining -= size;
                    if (size % 2 != 0 && remaining > 0)
                    {
                        file.seekg(1, std::ios::cur);
                        --remaining;
                    }
                }
                return false;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        AudioManager::AudioManager() :
            m_masterVolume(1.0f),
            m_pMasteringVoice(nullptr)
        {}

        /// <summary>
        /// オーディオマネージャーの初期化
        /// </summary>
        /// <returns>初期化の結果</returns>
        HRESULT AudioManager::OnAwake()
        {
            HRESULT hr;

            hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
            if (FAILED(hr))
            {
                return hr;
            }

            hr = XAudio2Create(&m_pXAudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
            if (FAILED(hr))
            {
                CoUninitialize();
                return hr;
            }

            hr = m_pXAudio2->CreateMasteringVoice(&m_pMasteringVoice);
            if (FAILED(hr))
            {
                m_pXAudio2.Reset();
                CoUninitialize();
                return hr;
            }

            return S_OK;
        }

        /// <summary>
        /// オーディオマネージャーの後片付け
        /// </summary>
        void AudioManager::OnDispose()
        {
            std::lock_guard lock(m_soundMutex);

            // 全ボイス破棄
            for (auto& pair : m_soundMap)
            {
                if (pair.second.pSourceVoice)
                {
                    StopInternal(pair.second);
                    pair.second.pSourceVoice->DestroyVoice();
                    pair.second.pSourceVoice = nullptr;
                }
            }

            m_soundMap.clear();

            if (m_pMasteringVoice)
            {
                m_pMasteringVoice->DestroyVoice();
                m_pMasteringVoice = nullptr;
            }

            if (m_pXAudio2)
            {
                m_pXAudio2.Reset();
                // 音声の初期化に失敗した場合は、OnAwakeで既に解放されている
                CoUninitialize();
            }
        }

        /// <summary>
        /// オーディオマネージャーの更新
        /// </summary>
        /// <param name="dt">デルタタイム（秒）</param>
        void AudioManager::Update(float dt)
        {
            // マスターフェード
            if (m_masterFade.isFading)
            {
                m_masterFade.timer += dt;

                if (m_masterFade.timer >= m_masterFade.duration)
                {
                    SetMasterVolume(0.0f);
                    m_masterFade.isFading = false;
                }
                else
                {
                    float rate = 1.0f - (m_masterFade.timer / m_masterFade.duration);
                    SetMasterVolume(m_masterFade.startVolume * rate);
                }
            }

            // 個別音のフェード処理
            std::lock_guard lock(m_soundMutex);
            for (auto& pair : m_soundMap)
            {
                SoundData& data = pair.second;

                if (data.isFading)
                {
                    data.fadeTimer += dt;

                    if (data.fadeTimer >= data.fadeDuration)
                    {
                        SetVolumeInternal(data, 0.0f);
                        StopInternal(data);
                        data.isFading = false;
                    }
                    else
                    {
                        float rate = 1.0f - (data.fadeTimer / data.fadeDuration);
                        SetVolumeInternal(data, data.fadeStartVolume * rate);
                    }
                }
            }
        }

        /// <summary>
        /// 未登録の音声だけを読み込み、初回再生に必要な形式と波形データを保持する
        /// </summary>
        /// <param name="key">音声のキー</param>
        /// <param name="filename">読み込むファイル名</param>
        /// <param name="isLoop">ループ再生するかどうか</param>
        /// <param name="volume">再生時の初期音量（0.0～1.0）</param>
        void AudioManager::PreloadSound(const std::string& key, const std::string& filename, bool isLoop, float volume)
        {
            {
                std::lock_guard lock(m_soundMutex);
                if (!m_pXAudio2 || m_soundMap.contains(key))
                {
                    return;
                }
            }

            // ファイルの読み込み中もメインスレッドで再生・更新できるようにする。
            SoundData data;
            if (!ReadWaveFile(filename, data.format, data.dsBuffer))
            {
                System::Debug::Logger::Warn("Failed to load sound file: ", filename);
                return;
            }

            data.xaBuffer.AudioBytes = static_cast<UINT32>(data.dsBuffer.size());
            data.xaBuffer.Flags      = XAUDIO2_END_OF_STREAM;
            data.xaBuffer.LoopCount  = isLoop ? XAUDIO2_LOOP_INFINITE : 0;
            data.volume              = std::clamp(volume, 0.0f, 1.0f);

            std::lock_guard lock(m_soundMutex);
            if (m_pXAudio2)
            {
                m_soundMap.try_emplace(key, std::move(data));
            }
        }

        /// <summary>
        /// メインスレッドで音声を同期読み込みして登録する
        /// </summary>
        /// <param name="key">音声のキー</param>
        /// <param name="filename">読み込むファイル名</param>
        /// <param name="isLoop">ループ再生するかどうか</param>
        /// <param name="volume">再生時の初期音量（0.0～1.0）</param>
        void AudioManager::LoadSound(const std::string& key, const std::string& filename, bool isLoop, float volume)
        {
            PreloadSound(key, filename, isLoop, volume);
        }

        /// <summary>
        /// 音声の再生
        /// </summary>
        /// <param name="key">再生したいサウンドのキー</param>
        void AudioManager::Play(const std::string& key)
        {
            std::lock_guard lock(m_soundMutex);
            auto it = m_soundMap.find(key);
            if (it == m_soundMap.end())
            {
                System::Debug::Logger::Warn("AudioManager::Play Key not found: ", key);
                return;
            }

            SoundData& data = it->second;
            if (!EnsureSourceVoice(data))
            {
                System::Debug::Logger::Warn("Failed to create source voice: ", key);
                return;
            }

            // 再生中の場合も先頭から再生し直す。
            StopInternal(data);

            // フェードなどの状態リセット
            data.isFading = false;
            SetVolumeInternal(data, data.volume);  // 音量を戻す

            HRESULT hr = data.pSourceVoice->SubmitSourceBuffer(&data.xaBuffer);

            if (SUCCEEDED(hr))
            {
                data.pSourceVoice->Start(0);
            }
        }

        /// <summary>
        /// 音声の停止
        /// </summary>
        /// <param name="key">停止したいサウンドのキー</param>
        void AudioManager::Stop(const std::string& key)
        {
            std::lock_guard lock(m_soundMutex);
            auto it = m_soundMap.find(key);

            if (it != m_soundMap.end())
            {
                StopInternal(it->second);
            }
        }

        /// <summary>
        /// 全ての音声を停止
        /// </summary>
        void AudioManager::StopAll()
        {
            std::lock_guard lock(m_soundMutex);
            for (auto& pair : m_soundMap)
            {
                StopInternal(pair.second);
            }
        }

        /// <summary>
        /// 一時停止からの再開
        /// </summary>
        /// <param name="key">再開したいサウンドのキー</param>
        void AudioManager::Resume(const std::string& key)
        {
            std::lock_guard lock(m_soundMutex);
            auto it = m_soundMap.find(key);

            if (it != m_soundMap.end() && it->second.pSourceVoice)
            {
                it->second.pSourceVoice->Start(0);
            }
        }

        /// <summary>
        /// 再生位置を維持したまま音声エンジンを一時停止する
        /// </summary>
        void AudioManager::Suspend()
        {
            if (m_pXAudio2)
            {
                m_pXAudio2->StopEngine();
            }
        }

        /// <summary>
        /// 音声エンジンの処理を再開する
        /// </summary>
        void AudioManager::Resume()
        {
            if (m_pXAudio2 && FAILED(m_pXAudio2->StartEngine()))
            {
                System::Debug::Logger::Warn("Failed to resume the audio engine.");
            }
        }

        /// <summary>
        /// マスターフェードアウト
        /// </summary>
        /// <param name="time">フェードアウトにかける時間</param>
        void AudioManager::FadeOutMaster(float time)
        {
            if (time <= 0.0f)
            {
                SetMasterVolume(0.0f);
                return;
            }

            m_masterFade = {true, m_masterVolume, 0.0f, time};
        }

        /// <summary>
        /// 個別フェードアウト
        /// </summary>
        /// <param name="key">フェードアウトしたいサウンドのキー</param>
        /// <param name="time">フェードアウトにかける時間</param>
        void AudioManager::FadeOut(const std::string& key, float time)
        {
            std::lock_guard lock(m_soundMutex);
            auto it = m_soundMap.find(key);

            if (it == m_soundMap.end())
            {
                return;
            }

            SoundData& data = it->second;

            if (time <= 0.0f)
            {
                SetVolumeInternal(data, 0.0f);
                return;
            }

            data.isFading        = true;
            data.fadeStartVolume = data.volume;  // 現在の個別音量から開始
            data.fadeTimer       = 0.0f;
            data.fadeDuration    = time;
        }

        /// <summary>
        /// サウンドに設定されている個別音量を取得する
        /// </summary>
        /// <param name="key">サウンドのキー</param>
        /// <returns>個別音量。未登録の場合は0</returns>
        float AudioManager::GetVolume(const std::string& key) const
        {
            std::lock_guard lock(m_soundMutex);
            const auto it = m_soundMap.find(key);
            return it != m_soundMap.end() ? it->second.volume : 0.0f;
        }

        /// <summary>
        /// マスター音量設定
        /// </summary>
        /// <param name="volume">設定する音量 (0.0f - 1.0f)</param>
        void AudioManager::SetMasterVolume(float volume)
        {
            m_masterVolume = (std::max)(0.0f, (std::min)(volume, 1.0f));

            if (m_pMasteringVoice)
            {
                m_pMasteringVoice->SetVolume(m_masterVolume);
            }
        }

        /// <summary>
        /// 個別音量設定
        /// </summary>
        /// <param name="key">音量設定したいサウンドのキー</param>
        /// <param name="volume">設定する音量 (0.0f - 1.0f)</param>
        void AudioManager::SetVolume(const std::string& key, float volume)
        {
            std::lock_guard lock(m_soundMutex);
            auto it = m_soundMap.find(key);

            if (it != m_soundMap.end())
            {
                it->second.volume = (std::max)(0.0f, (std::min)(volume, 1.0f));
                SetVolumeInternal(it->second, it->second.volume);
            }
        }

        /// <summary>
        /// 再生を中断せずに音声の再生速度と音程を変える
        /// </summary>
        /// <param name="key">サウンドのキー</param>
        /// <param name="ratio">元の再生速度を1とした倍率</param>
        void AudioManager::SetFrequencyRatio(const std::string& key, float ratio)
        {
            std::lock_guard lock(m_soundMutex);
            auto it = m_soundMap.find(key);
            if (it == m_soundMap.end())
            {
                return;
            }

            auto& data          = it->second;
            data.frequencyRatio = std::clamp(ratio, XAUDIO2_MIN_FREQ_RATIO, XAUDIO2_DEFAULT_FREQ_RATIO);
            if (data.pSourceVoice)
            {
                data.pSourceVoice->SetFrequencyRatio(data.frequencyRatio);
            }
        }

        /// <summary>
        /// 初回再生時にソースボイスを作成し、以降は同じボイスを再利用する
        /// </summary>
        /// <param name="data">再生する音声データ</param>
        /// <returns>ソースボイスが使用可能かどうか</returns>
        bool AudioManager::EnsureSourceVoice(SoundData& data)
        {
            if (data.pSourceVoice)
            {
                return true;
            }

            IXAudio2SourceVoice* voice = nullptr;
            if (!m_pXAudio2 || FAILED(m_pXAudio2->CreateSourceVoice(&voice, &data.format.Format)))
            {
                return false;
            }

            data.pSourceVoice        = voice;
            data.xaBuffer.pAudioData = data.dsBuffer.data();
            data.pSourceVoice->SetFrequencyRatio(data.frequencyRatio);
            return true;
        }

        /// <summary>
        /// 個別音量設定の内部関数
        /// </summary>
        /// <param name="data">設定したいサウンドの SoundData</param>
        /// <param name="volume">設定する音量 (0.0f - 1.0f)</param>
        void AudioManager::SetVolumeInternal(SoundData& data, float volume)
        {
            if (data.pSourceVoice)
            {
                data.pSourceVoice->SetVolume((std::max)(0.0f, (std::min)(volume, 1.0f)));
            }
        }

        /// <summary>
        /// 停止処理の内部関数
        /// </summary>
        /// <param name="data">停止したいサウンドの SoundData</param>
        void AudioManager::StopInternal(SoundData& data)
        {
            if (data.pSourceVoice)
            {
                data.pSourceVoice->Stop(0);
                data.pSourceVoice->FlushSourceBuffers();
            }
        }
    }  // namespace Audio
}  // namespace System
