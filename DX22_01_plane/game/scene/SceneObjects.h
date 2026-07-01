#pragma once

#include <cassert>
#include <functional>
#include <future>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/NonCopyable.h"
#include "game/object/GameObjectContainer.h"

namespace Game
{
    namespace Scene
    {
        /// <summary>
        /// シーンにあるゲームオブジェクトへの窓口を担うファザードクラス
        /// </summary>
        class SceneObjects : private Common::NonCopyable
        {
        private:
            using Container = Game::Object::GameObjectContainer;

        private:
            inline static std::unordered_map<std::string, my::observer_ptr<Container>> s_containers;

            /// <summary>
            /// 指定されたシーン名に対応するゲームオブジェクトコンテナを取得する内部関数
            /// </summary>
            /// <param name="sceneName">シーン名</param>
            /// <returns>ゲームオブジェクトコンテナへのポインタ, 見つからなかった場合はnullptr</returns>
            [[nodiscard]] static my::observer_ptr<Container> FindContainer(std::string_view sceneName)
            {
                auto it = s_containers.find(std::string(sceneName));
                if (it == s_containers.end())
                {
                    return nullptr;
                }

                return it->second;
            }

        public:
            SceneObjects() = delete;

            /// <summary>
            /// 指定されたシーン名に対応するゲームオブジェクトコンテナをバインドする
            /// </summary>
            /// <param name="sceneName">シーン名</param>
            /// <param name="container">ゲームオブジェクトコンテナ</param>
            static void Bind(std::string_view sceneName, Container& container)
            {
                s_containers[std::string(sceneName)] = &container;
            }

            /// <summary>
            /// 指定されたシーン名に対応するゲームオブジェクトコンテナのバインドを解除する
            /// </summary>
            /// <param name="sceneName">シーン名</param>
            /// <param name="container">ゲームオブジェクトコンテナ</param>
            static void Unbind(std::string_view sceneName, Container& container)
            {
                auto it = s_containers.find(std::string(sceneName));
                if (it != s_containers.end() && it->second == &container)
                {
                    s_containers.erase(it);
                }
            }

            /// <summary>
            /// 指定されたシーン名に対応するゲームオブジェクトを追加する
            /// </summary>
            /// <typeparam name="T">追加するゲームオブジェクトの型</typeparam>
            /// <param name="sceneName">シーン名</param>
            /// <param name="objectName">ゲームオブジェクト名</param>
            /// <param name="layer">ゲームオブジェクトのレイヤー</param>
            /// <param name="args">コンストラクタ引数</param>
            /// <returns>追加されたゲームオブジェクトへのポインタを返す非同期操作</returns>
            template<typename T, typename... Args>
            requires std::is_base_of_v<Game::Object::GameObject, T>
            [[nodiscard]] static std::future<my::observer_ptr<T>> Add(std::string_view sceneName,
                                                                      const Game::Object::GameObject::Name& objectName,
                                                                      Core::Layer layer,
                                                                      Args&&... args)
            {
                auto container = FindContainer(sceneName);
                assert(container);

                return container->RequestAddGameObject<T>(objectName, layer, std::forward<Args>(args)...);
            }

            /// <summary>
            /// 指定されたシーン名に対応するゲームオブジェクトを検索する
            /// </summary>
            /// <typeparam name="T">検索するゲームオブジェクトの型</typeparam>
            /// <param name="sceneName">シーン名</param>
            /// <param name="predicate">検索条件</param>
            /// <returns>指定された型のゲームオブジェクトへのポインタ, 見つからなかった場合はnullptr</returns>
            template<typename T>
            requires std::is_base_of_v<Game::Object::GameObject, T>
            [[nodiscard]] static my::observer_ptr<T> Find(std::string_view sceneName,
                                                          std::function<bool(my::observer_ptr<T>)> predicate = nullptr)
            {
                auto container = FindContainer(sceneName);
                if (!container)
                {
                    return nullptr;
                }

                return container->FindGameObject<T>(predicate);
            }

            /// <summary>
            /// 指定されたシーン名に対応するゲームオブジェクトをすべて検索する
            /// </summary>
            /// <typeparam name="T">検索するゲームオブジェクトの型</typeparam>
            /// <param name="sceneName">シーン名</param>
            /// <param name="predicate">検索条件</param>
            /// <returns>指定された型のゲームオブジェクトへのポインタのベクター, 見つからなかった場合は空のベクター</returns>
            template<typename T>
            requires std::is_base_of_v<Game::Object::GameObject, T>
            [[nodiscard]] static std::vector<my::observer_ptr<T>> FindAll(
                std::string_view sceneName,
                std::function<bool(my::observer_ptr<T>)> predicate = nullptr)
            {
                auto container = FindContainer(sceneName);
                if (!container)
                {
                    return {};
                }

                return container->FindGameObjects<T>(predicate);
            }

            /// <summary>
            /// 指定されたシーン名とゲームオブジェクト名に対応するゲームオブジェクトを検索する
            /// </summary>
            /// <typeparam name="T">検索するゲームオブジェクトの型</typeparam>
            /// <param name="sceneName">シーン名</param>
            /// <param name="objectName">ゲームオブジェクト名</param>
            /// <returns>指定された型のゲームオブジェクトへのポインタ, 見つからなかった場合はnullptr</returns>
            template<typename T>
            requires std::is_base_of_v<Game::Object::GameObject, T>
            [[nodiscard]] static my::observer_ptr<T> FindByName(std::string_view sceneName,
                                                                const Game::Object::GameObject::Name& objectName)
            {
                auto container = FindContainer(sceneName);
                if (!container)
                {
                    return nullptr;
                }

                return container->FindGameObjectByName<T>(objectName);
            }
        };
    }  // namespace Scene
}  // namespace Game