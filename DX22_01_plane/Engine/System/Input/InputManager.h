#pragma once

#include <d3d11.h>  // DirectX11を使うためのヘッダーファイル

#include <DirectXMath.h>  // DirextXの数学関連のヘッダーファイル
#include <Xinput.h>       //XInputを使うためのヘッダーファイル

#include "Engine/Common/Singleton.h"

#pragma comment(lib, "xinput.lib")  //XInputを使うために必要

#define XINPUT_A              0x1000
#define XINPUT_B              0x2000
#define XINPUT_X              0x4000
#define XINPUT_Y              0x8000
#define XINPUT_UP             0x0001
#define XINPUT_DOWN           0x0002
#define XINPUT_LEFT           0x0004
#define XINPUT_RIGHT          0x0008
#define XINPUT_START          0x0010
#define XINPUT_BACK           0x0020
#define XINPUT_LEFT_THUMB     0x0040  //左スティック押し込み
#define XINPUT_RIGHT_THUMB    0x0080  //右スティック押し込み
#define XINPUT_LEFT_SHOULDER  0x0100  //L
#define XINPUT_RIGHT_SHOULDER 0x0200  //R

#define VK_0                  0x30
#define VK_1                  0x31
#define VK_2                  0x32
#define VK_3                  0x33
#define VK_4                  0x34
#define VK_5                  0x35
#define VK_6                  0x36
#define VK_7                  0x37
#define VK_8                  0x38
#define VK_9                  0x39
#define VK_A                  0x41
#define VK_B                  0x42
#define VK_C                  0x43
#define VK_D                  0x44
#define VK_E                  0x45
#define VK_F                  0x46
#define VK_G                  0x47
#define VK_H                  0x48
#define VK_I                  0x49
#define VK_J                  0x4A
#define VK_K                  0x4B
#define VK_L                  0x4C
#define VK_M                  0x4D
#define VK_N                  0x4E
#define VK_O                  0x4F
#define VK_P                  0x50
#define VK_Q                  0x51
#define VK_R                  0x52
#define VK_S                  0x53
#define VK_T                  0x54
#define VK_U                  0x45
#define VK_V                  0x56
#define VK_W                  0x57
#define VK_X                  0x58
#define VK_Y                  0x59
#define VK_Z                  0x5A

namespace System
{
    namespace Input
    {
        /// <summary>
        /// 最後に操作した入力デバイス
        /// </summary>
        enum class InputDevice
        {
            Mouse,
            Keyboard,
            Gamepad
        };

        /// <summary>
        /// スティックの方向を表す列挙型
        /// </summary>
        enum class StickDirection
        {
            UP,
            DOWN,
            LEFT,
            RIGHT
        };

        /// <summary>
        /// ゲームプレイ入力を止めている間も、UIは操作を受け付ける
        /// </summary>
        enum class InputContext
        {
            Gameplay,
            UI
        };

        /// <summary>
        /// 入力検知の管理するクラス
        /// </summary>
        class InputManager : public Common::Singleton<InputManager>
        {
            friend class Common::Singleton<InputManager>;

        public:
            void ProcessMessage(const MSG& message);
            void Update();  //更新

            [[nodiscard]] InputDevice GetLastInputDevice() const;
            [[nodiscard]] bool IsGameplayInputBlocked() const;

            // キー入力・マウスボタン入力（VK_LBUTTON、VK_RBUTTONなど）
            [[nodiscard]] bool IsKeyPress(int key);                                                   //プレス(押している間ずっと)
            [[nodiscard]] bool IsKeyTrigger(int key, InputContext context = InputContext::Gameplay);  //トリガー(押し始めた時)
            [[nodiscard]] bool IsKeyRelease(int key);                                                 //リリース(押し終わった時)

            // マウス入力
            [[nodiscard]] POINT GetMousePosition() const;
            [[nodiscard]] DirectX::XMFLOAT2 GetMouseWheel(InputContext context = InputContext::Gameplay) const;
            void SetMousePosition(POINT position);

            //ボタン入力(コントローラー)
            [[nodiscard]] bool IsButtonPress(WORD btn);                                                   //プレス(押している間ずっと)
            [[nodiscard]] bool IsButtonTrigger(WORD btn, InputContext context = InputContext::Gameplay);  //トリガー(押し始めた時)
            [[nodiscard]] bool IsButtonRelease(WORD btn, InputContext context = InputContext::Gameplay);  //リリース(押し終わった時)

            //アナログスティック(コントローラー)
            [[nodiscard]] DirectX::XMFLOAT2 IsLeftAnalogStick(InputContext context = InputContext::Gameplay);
            [[nodiscard]] DirectX::XMFLOAT2 IsRightAnalogStick(void);

            // 指定方向へスティックを倒し始めたフレームだけ true
            [[nodiscard]] bool IsLeftAnalogStickTrigger(StickDirection direction, InputContext context = InputContext::Gameplay) const;
            [[nodiscard]] bool IsRightAnalogStickTrigger(StickDirection direction) const;

            //トリガー(コントローラー)
            [[nodiscard]] float IsLeftTrigger(void);
            [[nodiscard]] float IsRightTrigger(void);

            /// <summary>
            /// メニュー操作中などに、ゲームプレイ側へ入力を渡すか設定する
            /// </summary>
            void SetGameplayInputBlocked(bool blocked);

            //振動(コントローラー)
            //flame：振動を継続する時間(単位：フレーム)
            //powoe：振動の強さ(0～1)
            void SetVibration(int frame = 1, float powor = 1);

        private:
            InputDevice m_lastInputDevice = InputDevice::Mouse;

            // マウスのスクリーン座標とホイールの移動量
            POINT m_mousePosition {};
            DirectX::XMFLOAT2 m_mouseWheel {};
            DirectX::XMFLOAT2 m_pendingMouseWheel {};

            //キー入力情報を保存する変数
            BYTE keyState[256] {};
            BYTE keyState_old[256] {};

            //コントローラー入力情報を保存する変数
            XINPUT_STATE controllerState {};
            XINPUT_STATE controllerState_old {};

            int VibrationTime;  //振動継続時間をカウントする変数
            bool m_gameplayInputBlocked = false;

        private:
            InputManager();   //コンストラクタ
            ~InputManager();  //デストラクタ

            [[nodiscard]] bool IsGamepadInputStarted() const;
        };
    }  // namespace Input
}  // namespace System
