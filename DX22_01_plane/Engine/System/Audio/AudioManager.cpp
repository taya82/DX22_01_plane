//インクルード=================================================
#include "AudioManager.h"

#include <algorithm>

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
            /// RIFFチャンクを検索する
            /// </summary>
            /// <param name="hFile">検索対象のファイルハンドル</param>
            /// <param name="fourcc">検索するチャンクのFourCCコード</param>
            /// <param name="dwChunkSize">見つかったチャンクのサイズを受け取る参照</param>
            /// <param name="dwChunkDataPosition">見つかったチャンクのデータ位置を受け取る参照</param>
            /// <returns>検索の結果</returns>
            HRESULT FindChunk(HANDLE hFile, DWORD fourcc, DWORD& dwChunkSize, DWORD& dwChunkDataPosition)
            {
                HRESULT hr = S_OK;
                if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, 0, NULL, FILE_BEGIN))
                {
                    return HRESULT_FROM_WIN32(GetLastError());
                }

                DWORD dwChunkType;
                DWORD dwChunkDataSize;
                DWORD dwRIFFDataSize = 0;
                DWORD dwFileType;
                DWORD bytesRead = 0;
                DWORD dwOffset  = 0;

                while (hr == S_OK)
                {
                    DWORD dwRead;
                    if (0 == ReadFile(hFile, &dwChunkType, sizeof(DWORD), &dwRead, NULL))
                    {
                        hr = HRESULT_FROM_WIN32(GetLastError());
                    }
                    if (0 == ReadFile(hFile, &dwChunkDataSize, sizeof(DWORD), &dwRead, NULL))
                    {
                        hr = HRESULT_FROM_WIN32(GetLastError());
                    }

                    switch (dwChunkType)
                    {
                        case fourccRIFF:
                            dwRIFFDataSize  = dwChunkDataSize;
                            dwChunkDataSize = 4;
                            if (0 == ReadFile(hFile, &dwFileType, sizeof(DWORD), &dwRead, NULL))
                            {
                                hr = HRESULT_FROM_WIN32(GetLastError());
                            }
                            break;

                        default:
                            if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, dwChunkDataSize, NULL, FILE_CURRENT))
                            {
                                return HRESULT_FROM_WIN32(GetLastError());
                            }
                    }

                    dwOffset += sizeof(DWORD) * 2;
                    if (dwChunkType == fourcc)
                    {
                        dwChunkSize         = dwChunkDataSize;
                        dwChunkDataPosition = dwOffset;
                        return S_OK;
                    }
                    dwOffset += dwChunkDataSize;
                    if (bytesRead >= dwRIFFDataSize)
                    {
                        return S_FALSE;
                    }
                }
                return S_OK;
            }

            /// <summary>
            /// チャンクのデータを読み込む
            /// </summary>
            /// <param name="hFile">読み込み対象のファイルハンドル</param>
            /// <param name="buffer">データを受け取るバッファ</param>
            /// <param name="buffersize">読み込むデータのサイズ</param>
            /// <param name="bufferoffset">ファイル内の読み込み開始位置</param>
            /// <returns>読み込みの結果</returns>
            HRESULT ReadChunkData(HANDLE hFile, void* buffer, DWORD buffersize, DWORD bufferoffset)
            {
                HRESULT hr = S_OK;
                if (INVALID_SET_FILE_POINTER == SetFilePointer(hFile, bufferoffset, NULL, FILE_BEGIN))
                {
                    return HRESULT_FROM_WIN32(GetLastError());
                }
                DWORD dwRead;
                if (0 == ReadFile(hFile, buffer, buffersize, &dwRead, NULL))
                {
                    hr = HRESULT_FROM_WIN32(GetLastError());
                }
                return hr;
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

            // BGMは曲ごとの音量差を抑え、走行中の合図が聞こえるようにする。
            LoadSound("TitleBGM", "Assets/BGM/TitleBGM.wav", true, 0.48f);
            LoadSound("ResultBGM", "Assets/BGM/ResultBGM.wav", true, 0.50f);
            LoadSound("StageBGM", "Assets/BGM/StageBGM.wav", true, 0.60f);
            LoadSound("FreeRunBGM", "Assets/BGM/FreeRunBGM.wav", true, 0.64f);

            // 走行ループは車速、駆動、接地状態に合わせて音量を変える。
            LoadSound("EngineIdleSE", "Assets/SE/EngineIdle.wav", true, 0.0f);
            LoadSound("EngineDriveSE", "Assets/SE/EngineDrive.wav", true, 0.0f);
            LoadSound("SandRollSE", "Assets/SE/SandRoll.wav", true, 0.0f);
            LoadSound("WindSpeedSE", "Assets/SE/WindSpeed.wav", true, 0.0f);
            LoadSound("LandingSE", "Assets/SE/Landing.wav", false, 0.66f);
            LoadSound("SandLaunchSE", "Assets/SE/SandLaunch.wav", false, 0.46f);

            // タイトルの発進前の空転
            LoadSound("SandSlipSE", "Assets/SE/SandSlip.wav", true, 0.32f);

            // レースの合図
            LoadSound("CountdownSE", "Assets/SE/Countdown.wav", false, 0.48f);
            LoadSound("GoSE", "Assets/SE/Go.wav", false, 0.64f);
            LoadSound("CheckpointSE", "Assets/SE/Checkpoint.wav", false, 0.68f);
            LoadSound("FinishSE", "Assets/SE/Finish.wav", false, 0.58f);

            // メニュー操作
            LoadSound("UiMoveSE", "Assets/SE/UiMove.wav", false, 0.62f);
            LoadSound("UiConfirmSE", "Assets/SE/UiConfirm.wav", false, 0.68f);
            LoadSound("UiBackSE", "Assets/SE/UiBack.wav", false, 0.62f);
            LoadSound("UiOpenSE", "Assets/SE/UiOpen.wav", false, 0.55f);
            LoadSound("PresetSuccessSE", "Assets/SE/PresetSuccess.wav", false, 0.60f);
            LoadSound("UiErrorSE", "Assets/SE/UiError.wav", false, 0.64f);

            // 砂漠の環境音、サスペンション調整、自己ベスト更新
            LoadSound("DesertWindSE", "Assets/SE/DesertWind.wav", true, 0.21f);
            LoadSound("UiTickSE", "Assets/SE/UiTick.wav", false, 0.44f);
            LoadSound("NewRecordSE", "Assets/SE/NewRecord.wav", false, 1.00f);

            return S_OK;
        }

        /// <summary>
        /// オーディオマネージャーの後片付け
        /// </summary>
        void AudioManager::OnDispose()
        {
            StopAll();

            // 全ボイス破棄
            for (auto& pair : m_soundMap)
            {
                if (pair.second.pSourceVoice)
                {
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
        /// 音声データのロード
        /// </summary>
        /// <param name="key">設定するキー</param>
        /// <param name="filename">読み込むファイル名</param>
        /// <param name="isLoop">ループ再生するかどうか</param>
        /// <param name="volume">再生時の初期音量（0.0～1.0）</param>
        void AudioManager::LoadSound(const std::string& key, const std::string& filename, bool isLoop, float volume)
        {
            HRESULT hr;
            HANDLE hFile;
            DWORD dwChunkSize;
            DWORD dwChunkPosition;
            DWORD filetype;

            // ファイルを開く
            hFile = CreateFileA(filename.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            if (hFile == INVALID_HANDLE_VALUE)
            {
                System::Debug::Logger::Warn("Failed to open sound file: ", filename);
                return;  // 失敗
            }

            SetFilePointer(hFile, 0, NULL, FILE_BEGIN);

            // RIFFチャンク検索
            hr = FindChunk(hFile, fourccRIFF, dwChunkSize, dwChunkPosition);
            if (FAILED(hr))
            {
                CloseHandle(hFile);
                return;
            }

            ReadChunkData(hFile, &filetype, sizeof(DWORD), dwChunkPosition);
            if (filetype != fourccWAVE)
            {
                CloseHandle(hFile);
                return;
            }

            // フォーマット読み込み
            SoundData newData;  // 一時データ作成

            hr = FindChunk(hFile, fourccFMT, dwChunkSize, dwChunkPosition);
            if (FAILED(hr))
            {
                CloseHandle(hFile);
                return;
            }

            ReadChunkData(hFile, &newData.wfx, dwChunkSize, dwChunkPosition);

            // データチャンク読み込み
            hr = FindChunk(hFile, fourccDATA, dwChunkSize, dwChunkPosition);
            if (FAILED(hr))
            {
                CloseHandle(hFile);
                return;
            }

            newData.dsBuffer.resize(dwChunkSize);
            ReadChunkData(hFile, newData.dsBuffer.data(), dwChunkSize, dwChunkPosition);

            CloseHandle(hFile);

            // ソースボイス作成
            hr = m_pXAudio2->CreateSourceVoice(&newData.pSourceVoice, &(newData.wfx.Format));
            if (FAILED(hr))
            {
                return;
            }

            // バッファ設定
            newData.xaBuffer.AudioBytes = dwChunkSize;
            newData.xaBuffer.Flags      = XAUDIO2_END_OF_STREAM;
            newData.xaBuffer.LoopCount  = isLoop ? XAUDIO2_LOOP_INFINITE : 0;
            newData.volume              = std::clamp(volume, 0.0f, 1.0f);

            // キーがあれば何もしない、なければ挿入
            auto [it, success] = m_soundMap.try_emplace(key, std::move(newData));

            if (success)
            {
                // マップ内の実体に対してポインタをセット
                it->second.xaBuffer.pAudioData = it->second.dsBuffer.data();
            }
            else
            {
                // 失敗したら、作成したソースボイスを破棄して終了
                newData.pSourceVoice->DestroyVoice();
                newData.pSourceVoice = nullptr;
            }
        }

        /// <summary>
        /// 音声の再生
        /// </summary>
        /// <param name="key">再生したいサウンドのキー</param>
        void AudioManager::Play(const std::string& key)
        {
            // キー検索
            auto it = m_soundMap.find(key);

            if (it == m_soundMap.end())
            {
                System::Debug::Logger::Warn("AudioManager::Play Key not found: ", key);

                return;  // 存在しない
            }

            SoundData& data = it->second;

            if (!data.pSourceVoice)
            {
                return;
            }

            // 再生準備
            data.pSourceVoice->Stop(0);
            data.pSourceVoice->FlushSourceBuffers();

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
            auto it = m_soundMap.find(key);
            if (it != m_soundMap.end() && it->second.pSourceVoice)
            {
                it->second.pSourceVoice->SetFrequencyRatio(std::clamp(ratio, XAUDIO2_MIN_FREQ_RATIO, XAUDIO2_DEFAULT_FREQ_RATIO));
            }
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
