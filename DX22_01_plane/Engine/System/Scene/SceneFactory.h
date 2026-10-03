#pragma once

#include <functional>
#include <memory>
#include <shared_mutex>
#include <string>

#include "engine/common/NonCopyable.h"

namespace System
{
    namespace Scene
    {
        class Scene;

        /// <summary>
        /// シーンを生成するクラス
        /// </summary>
        class SceneFactory : private Common::NonCopyable
        {
        public:
            using Creator = std::function<std::unique_ptr<Scene>()>;

        public:
            SceneFactory() = delete;

            /// <summary>
            /// シーンの登録
            /// </summary>
            /// <param name="name">シーンの名前</param>
            /// <param name="creator">シーンを生成する関数</param>
            static void Register(std::string_view name, Creator creator)
            {
                std::unique_lock lock(s_mutex);

                GetRegistry()[std::string(name)] = std::move(creator);
            }

            /// <summary>
            /// シーンの生成
            /// </summary>
            /// <param name="name">シーンの名前</param>
            /// <returns>
            /// <para>生成されたシーンのポインタ</para>
            /// <para>存在しないシーン名が指定された場合は nullptr を返す</para>
            /// </returns>
            [[nodiscard]] static std::unique_ptr<Scene> Create(std::string_view sceneName)
            {
                std::shared_lock lock(s_mutex);

                const std::string name(sceneName);
                auto& reg = GetRegistry();

                auto it = reg.find(name);
                if (it == reg.end())
                {
                    return nullptr;
                }

                return it->second();
            }

        private:
            /// <summary>
            /// シーンの登録情報を保持するマップを取得する
            /// </summary>
            /// <returns>シーンの登録情報を保持するマップの参照</returns>
            static std::unordered_map<std::string, Creator>& GetRegistry()
            {
                static std::unordered_map<std::string, Creator> s_registry;
                return s_registry;
            }

            static inline std::shared_mutex s_mutex;
        };

        /// <summary>
        /// クラス名から名前空間を除いたシーン名を抽出する
        /// </summary>
        /// <param name="fullName">フルクラス名（名前空間を含む）</param>
        /// <returns>名前空間を除いたクラス名</returns>
        [[nodiscard]] constexpr std::string_view ExtractSceneClassName(std::string_view fullName)
        {
            auto pos = fullName.rfind(':');
            return pos == std::string_view::npos ? fullName : fullName.substr(pos + 1);
        }
    }  // namespace Scene
}  // namespace System

#define REGISTER_SCENE_IMPL(SceneType, Counter)                                                         \
    namespace                                                                                           \
    {                                                                                                   \
        struct SceneRegistrar_##Counter                                                                 \
        {                                                                                               \
            SceneRegistrar_##Counter()                                                                  \
            {                                                                                           \
                System::Scene::SceneFactory::Register(System::Scene::ExtractSceneClassName(#SceneType), \
                                                      []()                                              \
                                                      {                                                 \
                                                          return std::make_unique<SceneType>();         \
                                                      });                                               \
            }                                                                                           \
        } s_registrar_##Counter;                                                                        \
    }

/// <summary>
/// シーンを登録するマクロ
/// </summary>
#define REGISTER_SCENE(SceneType) REGISTER_SCENE_IMPL(SceneType, __LINE__)