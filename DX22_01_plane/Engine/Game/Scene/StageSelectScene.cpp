//インクルード=================================================
#include "StageSelectScene.h"

#include "Engine/System/Scene/SceneFactory.h"
#include "SceneTypes.h"

// シーンをファクトリーに登録
REGISTER_SCENE(Game::Scene::StageSelectScene);

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// ステージ選択メニューから始まるタイトルシーンとして初期化する
        /// </summary>
        StageSelectScene::StageSelectScene() :
            TitleScene(STAGE_SELECT_SCENE, StartScreen::StageSelect)
        {}
    }  // namespace Scene
}  // namespace Game
