//インクルード=================================================
#include "InputManager.h"

namespace System
{
    namespace Input
    {
        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        InputManager::InputManager() :
            VibrationTime(0)
        {}

        /// <summary>
        /// 振動を止める
        /// </summary>
        InputManager::~InputManager()
        {
            //振動を終了させる
            XINPUT_VIBRATION vibration;
            ZeroMemory(&vibration, sizeof(XINPUT_VIBRATION));
            vibration.wLeftMotorSpeed  = 0;
            vibration.wRightMotorSpeed = 0;
            XInputSetState(0, &vibration);
        }

        /// <summary>
        /// 入力情報の更新
        /// </summary>
        void InputManager::Update()
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);

            //1フレーム前の入力を記録しておく
            for (int i = 0; i < 256; i++)
            {
                keyState_old[i] = keyState[i];
            }
            controllerState_old = controllerState;

            //キー入力を更新
            BOOL hr = GetKeyboardState(keyState);

            //コントローラー入力を更新(XInput)
            XInputGetState(0, &controllerState);

            //振動継続時間をカウント
            if (VibrationTime > 0)
            {
                VibrationTime--;
                if (VibrationTime == 0)
                {  //振動継続時間が経った時に振動を止める
                    XINPUT_VIBRATION vibration;
                    ZeroMemory(&vibration, sizeof(XINPUT_VIBRATION));
                    vibration.wLeftMotorSpeed  = 0;
                    vibration.wRightMotorSpeed = 0;
                    XInputSetState(0, &vibration);
                }
            }
        }

        /// <summary>
        /// ゲームプレイ側の入力が無効化されているか取得する
        /// </summary>
        /// <returns>無効化されているかどうか</returns>
        bool InputManager::IsGameplayInputBlocked() const
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);
            return m_gameplayInputBlocked;
        }

        /// <summary>
        /// キー入力の取得（プレス）
        /// </summary>
        /// <param name="key">取得するキーのコード</param>
        /// <returns>キーが押されているかどうか</returns>
        bool InputManager::IsKeyPress(int key)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return false;
            }
            return keyState[key] & 0x80;
        }

        /// <summary>
        /// キー入力の取得（トリガー）
        /// </summary>
        /// <param name="key">取得するキーのコード</param>
        /// <returns>キーが押し始めたかどうか</returns>
        bool InputManager::IsKeyTrigger(int key)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return false;
            }
            return (keyState[key] & 0x80) && !(keyState_old[key] & 0x80);
        }

        /// <summary>
        /// キー入力の取得（リリース）
        /// </summary>
        /// <param name="key">取得するキーのコード</param>
        /// <returns>キーが押し終わったかどうか</returns>
        bool InputManager::IsKeyRelease(int key)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return false;
            }
            return !(keyState[key] & 0x80) && (keyState_old[key] & 0x80);
        }

        /// <summary>
        /// ボタン入力の取得（プレス）
        /// </summary>
        /// <param name="btn">取得するボタンのコード</param>
        /// <returns>ボタンが押されているかどうか</returns>
        bool InputManager::IsButtonPress(WORD btn)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return false;
            }
            return (controllerState.Gamepad.wButtons & btn) != 0;
        }

        /// <summary>
        /// ボタン入力の取得（トリガー）
        /// </summary>
        /// <param name="btn">取得するボタンのコード</param>
        /// <returns>ボタンが押し始めたかどうか</returns>
        bool InputManager::IsButtonTrigger(WORD btn)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return false;
            }
            return (controllerState.Gamepad.wButtons & btn) != 0 && (controllerState_old.Gamepad.wButtons & btn) == 0;
        }

        /// <summary>
        /// ボタン入力の取得（リリース）
        /// </summary>
        /// <param name="btn">取得するボタンのコード</param>
        /// <returns>ボタンが押し終わったかどうか</returns>
        bool InputManager::IsButtonRelease(WORD btn)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return false;
            }
            return (controllerState.Gamepad.wButtons & btn) == 0 && (controllerState_old.Gamepad.wButtons & btn) != 0;
        }

        /// <summary>
        /// 左アナログスティックの入力の取得
        /// </summary>
        /// <returns>左アナログスティックの入力値</returns>
        DirectX::XMFLOAT2 InputManager::IsLeftAnalogStick(void)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return {};
            }
            SHORT x = controllerState.Gamepad.sThumbLX;  // -32768～32767
            SHORT y = controllerState.Gamepad.sThumbLY;  // -32768～32767

            DirectX::XMFLOAT2 res {};
            res.x = x / 32767.0f;  //-1～1
            res.y = y / 32767.0f;  //-1～1
            return res;
        }

        /// <summary>
        /// 右アナログスティックの入力の取得
        /// </summary>
        /// <returns>右アナログスティックの入力値</returns>
        DirectX::XMFLOAT2 InputManager::IsRightAnalogStick(void)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return {};
            }
            SHORT x = controllerState.Gamepad.sThumbRX;  // -32768～32767
            SHORT y = controllerState.Gamepad.sThumbRY;  // -32768～32767

            DirectX::XMFLOAT2 res {};
            res.x = x / 32767.0f;  //-1～1
            res.y = y / 32767.0f;  //-1～1
            return res;
        }

        /// <summary>
        /// 左トリガーの入力の取得
        /// </summary>
        /// <returns>左トリガーの入力値</returns>
        float InputManager::IsLeftTrigger(void)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return 0.0f;
            }
            BYTE t = controllerState.Gamepad.bLeftTrigger;  // 0～255
            return t / 255.0f;
        }

        /// <summary>
        /// 右トリガーの入力の取得
        /// </summary>
        /// <returns>右トリガーの入力値</returns>
        float InputManager::IsRightTrigger(void)
        {
            std::shared_lock<std::shared_mutex> lock(m_mtx);

            if (m_gameplayInputBlocked)
            {
                return 0.0f;
            }
            BYTE t = controllerState.Gamepad.bRightTrigger;  // 0～255
            return t / 255.0f;
        }

        /// <summary>
        /// ゲームプレイ側の入力取得を一時的に無効化する
        /// </summary>
        /// <param name="blocked">無効化するかどうか</param>
        void InputManager::SetGameplayInputBlocked(bool blocked)
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);
            m_gameplayInputBlocked = blocked;
        }

        /// <summary>
        /// コントローラーの振動を設定する
        /// </summary>
        /// <param name="frame">振動を継続する時間（単位：フレーム）</param>
        /// <param name="powor">振動の強さ（0.0～1.0）</param>
        void InputManager::SetVibration(int frame, float powor)
        {
            std::unique_lock<std::shared_mutex> lock(m_mtx);

            // XINPUT_VIBRATION構造体のインスタンスを作成
            XINPUT_VIBRATION vibration;
            ZeroMemory(&vibration, sizeof(XINPUT_VIBRATION));

            // モーターの強度を設定（0～65535）
            vibration.wLeftMotorSpeed  = (WORD)(powor * 65535.0f);
            vibration.wRightMotorSpeed = (WORD)(powor * 65535.0f);
            XInputSetState(0, &vibration);

            //振動継続時間を代入
            VibrationTime = frame;
        }
    }  // namespace Input
}  // namespace System
