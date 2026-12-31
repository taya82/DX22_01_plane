//インクルード=================================================
#include "InputManager.h"

namespace System
{
    namespace Input
    {
        namespace
        {
            constexpr int STICK_TRIGGER_THRESHOLD = 16384;  // 軸の最大入力の約50%

            /// <summary>
            /// スティックやトリガーがデッドゾーンを超えた瞬間を判定する
            /// </summary>
            bool IsAxisInputStarted(int current, int previous, int deadZone)
            {
                return (current > deadZone && previous <= deadZone) || (current < -deadZone && previous >= -deadZone);
            }

            /// <summary>
            /// スティックが指定された方向に傾いているかを判定する
            /// </summary>
            /// <param name="x">スティックのX軸の値</param>
            /// <param name="y">スティックのY軸の値</param>
            /// <param name="direction">判定する方向</param>
            /// <returns>指定された方向に傾いているかどうか</returns>
            bool IsStickTilted(SHORT x, SHORT y, StickDirection direction)
            {
                switch (direction)
                {
                    case StickDirection::UP:
                        return y >= STICK_TRIGGER_THRESHOLD;
                    case StickDirection::DOWN:
                        return y <= -STICK_TRIGGER_THRESHOLD;
                    case StickDirection::LEFT:
                        return x <= -STICK_TRIGGER_THRESHOLD;
                    case StickDirection::RIGHT:
                        return x >= STICK_TRIGGER_THRESHOLD;
                }
                return false;
            }
        }  // namespace

        /// <summary>
        /// メンバ変数の初期化
        /// </summary>
        InputManager::InputManager() :
            VibrationTime(0)
        {
            GetCursorPos(&m_mousePosition);
        }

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
        /// キーボードとマウスの入力をメッセージの受信順に反映する
        /// </summary>
        /// <param name="message">ゲームウィンドウのメッセージ</param>
        void InputManager::ProcessMessage(const MSG& message)
        {
            switch (message.message)
            {
                case WM_KEYDOWN:
                case WM_SYSKEYDOWN:
                    // キーを押し続けている間のリピートは新しい操作に含めない
                    if ((HIWORD(message.lParam) & KF_REPEAT) == 0)
                    {
                        m_lastInputDevice = InputDevice::Keyboard;
                    }
                    return;

                case WM_MOUSEMOVE:
                case WM_NCMOUSEMOVE:
                    // ウィンドウの移動やカメラ操作による同一座標への通知を除外する
                    if (message.pt.x == m_mousePosition.x && message.pt.y == m_mousePosition.y)
                    {
                        return;
                    }
                    break;

                case WM_LBUTTONDOWN:
                case WM_RBUTTONDOWN:
                case WM_MBUTTONDOWN:
                case WM_XBUTTONDOWN:
                    break;

                case WM_MOUSEWHEEL:
                    // トラックパッドなどの細かいスクロールもフレーム単位で合算する
                    m_pendingMouseWheel.y += static_cast<float>(GET_WHEEL_DELTA_WPARAM(message.wParam)) / WHEEL_DELTA;
                    break;

                case WM_MOUSEHWHEEL:
                    m_pendingMouseWheel.x += static_cast<float>(GET_WHEEL_DELTA_WPARAM(message.wParam)) / WHEEL_DELTA;
                    break;

                default:
                    return;
            }

            m_mousePosition   = message.pt;
            m_lastInputDevice = InputDevice::Mouse;
        }

        /// <summary>
        /// 入力情報の更新
        /// </summary>
        void InputManager::Update()
        {
            //1フレーム前の入力を記録しておく
            for (int i = 0; i < 256; i++)
            {
                keyState_old[i] = keyState[i];
            }
            controllerState_old = controllerState;

            //キー入力を更新
            BOOL hr = GetKeyboardState(keyState);

            // ホイールの移動量はこのフレームでのみ使用する
            m_mouseWheel        = m_pendingMouseWheel;
            m_pendingMouseWheel = {};

            //コントローラー入力を更新(XInput)
            if (XInputGetState(0, &controllerState) != ERROR_SUCCESS)
            {
                controllerState = {};
            }

            if (IsGamepadInputStarted())
            {
                m_lastInputDevice = InputDevice::Gamepad;
            }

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
        /// 最後に操作した入力デバイスを取得する
        /// </summary>
        /// <returns>最後に操作した入力デバイス</returns>
        InputDevice InputManager::GetLastInputDevice() const
        {
            return m_lastInputDevice;
        }

        /// <summary>
        /// ゲームプレイ側の入力が無効化されているか取得する
        /// </summary>
        /// <returns>無効化されているかどうか</returns>
        bool InputManager::IsGameplayInputBlocked() const
        {
            return m_gameplayInputBlocked;
        }

        /// <summary>
        /// キー入力の取得（プレス）
        /// </summary>
        /// <param name="key">取得するキーのコード</param>
        /// <returns>キーが押されているかどうか</returns>
        bool InputManager::IsKeyPress(int key)
        {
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
        /// <param name="context">入力を使用する操作の種類</param>
        /// <returns>キーが押し始めたかどうか</returns>
        bool InputManager::IsKeyTrigger(int key, InputContext context)
        {
            if (m_gameplayInputBlocked && context == InputContext::Gameplay)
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
            if (m_gameplayInputBlocked)
            {
                return false;
            }

            return !(keyState[key] & 0x80) && (keyState_old[key] & 0x80);
        }

        /// <summary>
        /// マウスの位置を取得する
        /// </summary>
        /// <returns>スクリーン座標でのマウスの位置</returns>
        POINT InputManager::GetMousePosition() const
        {
            return m_mousePosition;
        }

        /// <summary>
        /// マウスホイールの移動量を取得する
        /// </summary>
        /// <param name="context">入力を使用する操作の種類</param>
        /// <returns>このフレームの横方向と縦方向のスクロール量</returns>
        DirectX::XMFLOAT2 InputManager::GetMouseWheel(InputContext context) const
        {
            if (m_gameplayInputBlocked && context == InputContext::Gameplay)
            {
                return {};
            }

            return m_mouseWheel;
        }

        /// <summary>
        /// ゲーム側からの移動をマウス操作として扱わないように位置を更新する
        /// </summary>
        /// <param name="position">移動先のスクリーン座標</param>
        void InputManager::SetMousePosition(POINT position)
        {
            if (SetCursorPos(position.x, position.y))
            {
                m_mousePosition = position;
            }
        }

        /// <summary>
        /// コントローラーで新しい操作を開始したか判定する
        /// </summary>
        /// <returns>ボタンを押したか、スティックやトリガーの入力がデッドゾーンを超えた瞬間かどうか</returns>
        bool InputManager::IsGamepadInputStarted() const
        {
            const auto& current  = controllerState.Gamepad;
            const auto& previous = controllerState_old.Gamepad;

            return (current.wButtons & ~previous.wButtons) != 0
                   || IsAxisInputStarted(current.sThumbLX, previous.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
                   || IsAxisInputStarted(current.sThumbLY, previous.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
                   || IsAxisInputStarted(current.sThumbRX, previous.sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE)
                   || IsAxisInputStarted(current.sThumbRY, previous.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE)
                   || IsAxisInputStarted(current.bLeftTrigger, previous.bLeftTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
                   || IsAxisInputStarted(current.bRightTrigger, previous.bRightTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
        }

        /// <summary>
        /// ボタン入力の取得（プレス）
        /// </summary>
        /// <param name="btn">取得するボタンのコード</param>
        /// <returns>ボタンが押されているかどうか</returns>
        bool InputManager::IsButtonPress(WORD btn)
        {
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
        /// <param name="context">入力を使用する操作の種類</param>
        /// <returns>ボタンが押し始めたかどうか</returns>
        bool InputManager::IsButtonTrigger(WORD btn, InputContext context)
        {
            if (m_gameplayInputBlocked && context == InputContext::Gameplay)
            {
                return false;
            }

            return (controllerState.Gamepad.wButtons & btn) != 0 && (controllerState_old.Gamepad.wButtons & btn) == 0;
        }

        /// <summary>
        /// ボタン入力の取得（リリース）
        /// </summary>
        /// <param name="btn">取得するボタンのコード</param>
        /// <param name="context">入力を使用する操作の種類</param>
        /// <returns>ボタンが押し終わったかどうか</returns>
        bool InputManager::IsButtonRelease(WORD btn, InputContext context)
        {
            if (m_gameplayInputBlocked && context == InputContext::Gameplay)
            {
                return false;
            }

            return (controllerState.Gamepad.wButtons & btn) == 0 && (controllerState_old.Gamepad.wButtons & btn) != 0;
        }

        /// <summary>
        /// 左アナログスティックの入力の取得
        /// </summary>
        /// <param name="context">入力を使用する操作の種類</param>
        /// <returns>左アナログスティックの入力値</returns>
        DirectX::XMFLOAT2 InputManager::IsLeftAnalogStick(InputContext context)
        {
            if (m_gameplayInputBlocked && context == InputContext::Gameplay)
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
        /// 左スティックが指定方向のしきい値に達した瞬間を取得する
        /// </summary>
        /// <param name="direction">判定する方向</param>
        /// <param name="context">入力を使用する操作の種類</param>
        /// <returns>指定方向に傾いた瞬間かどうか</returns>
        bool InputManager::IsLeftAnalogStickTrigger(StickDirection direction, InputContext context) const
        {
            if (m_gameplayInputBlocked && context == InputContext::Gameplay)
            {
                return false;
            }

            const auto& current  = controllerState.Gamepad;
            const auto& previous = controllerState_old.Gamepad;
            return IsStickTilted(current.sThumbLX, current.sThumbLY, direction) && !IsStickTilted(previous.sThumbLX, previous.sThumbLY, direction);
        }

        /// <summary>
        /// 右スティックが指定方向のしきい値に達した瞬間を取得する
        /// </summary>
        /// <param name="direction">判定する方向</param>
        /// <returns>指定方向に傾いた瞬間かどうか</returns>
        bool InputManager::IsRightAnalogStickTrigger(StickDirection direction) const
        {
            if (m_gameplayInputBlocked)
            {
                return false;
            }

            const auto& current  = controllerState.Gamepad;
            const auto& previous = controllerState_old.Gamepad;
            return IsStickTilted(current.sThumbRX, current.sThumbRY, direction) && !IsStickTilted(previous.sThumbRX, previous.sThumbRY, direction);
        }

        /// <summary>
        /// 左トリガーの入力の取得
        /// </summary>
        /// <returns>左トリガーの入力値</returns>
        float InputManager::IsLeftTrigger(void)
        {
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
            m_gameplayInputBlocked = blocked;
        }

        /// <summary>
        /// コントローラーの振動を設定する
        /// </summary>
        /// <param name="frame">振動を継続する時間（単位：フレーム）</param>
        /// <param name="powor">振動の強さ（0.0～1.0）</param>
        void InputManager::SetVibration(int frame, float powor)
        {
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
