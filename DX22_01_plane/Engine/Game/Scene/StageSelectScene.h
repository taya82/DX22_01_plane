#pragma once

#include "Engine/Common/TypeInfoMacro.h"
#include "TitleScene.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// ロゴの演出を飛ばし、ステージ選択メニューを開いた状態から始めるタイトルシーン。
        /// キャンセルすると、ロードを挟まずにタイトルロゴの表示へ戻る
        /// </summary>
        class StageSelectScene : public TitleScene
        {
            TYPE_INFO(StageSelectScene, &TitleScene::s_typeInfo);

        public:
            StageSelectScene();
        };
    }  // namespace Scene
}  // namespace Game
