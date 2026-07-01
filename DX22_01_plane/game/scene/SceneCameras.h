#pragma once

#include <cassert>
#include <my/observer_ptr.h>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>

#include "common/NonCopyable.h"

namespace Game
{
    namespace Component
    {
        class Camera;
    }

    namespace Scene
    {
        /// <summary>
        /// シーンにあるカメラへの窓口を担うファザードクラス
        /// </summary>
        class SceneCameras : private Common::NonCopyable
        {
        private:
            using CameraTable = std::unordered_map<std::string, my::observer_ptr<Component::Camera>>;

        private:
            inline static std::unordered_map<std::string, my::observer_ptr<CameraTable>> s_cameraTables;

            /// <summary>
            /// 指定されたシーン名に対応するカメラテーブルを取得する内部関数
            /// </summary>
            /// <param name="sceneName">シーン名</param>
            /// <returns>カメラテーブルへのポインタ</returns>
            [[nodiscard]] static my::observer_ptr<CameraTable> FindCameraTable(std::string_view sceneName)
            {
                auto it = s_cameraTables.find(std::string(sceneName));
                if (it == s_cameraTables.end())
                {
                    return nullptr;
                }

                return it->second;
            }

        public:
            SceneCameras() = delete;

            /// <summary>
            /// 指定されたシーン名に対応するカメラテーブルをバインドする
            /// </summary>
            /// <param name="sceneName">シーン名</param>
            /// <param name="cameras">カメラテーブル</param>
            static void Bind(std::string_view sceneName, CameraTable& cameras)
            {
                s_cameraTables[std::string(sceneName)] = &cameras;
            }

            /// <summary>
            /// 指定されたシーン名に対応するカメラテーブルのバインドを解除する
            /// </summary>
            /// <param name="sceneName">シーン名</param>
            /// <param name="cameras">カメラテーブル</param>
            static void Unbind(std::string_view sceneName, CameraTable& cameras)
            {
                auto it = s_cameraTables.find(std::string(sceneName));
                if (it != s_cameraTables.end() && it->second == &cameras)
                {
                    s_cameraTables.erase(it);
                }
            }

            /// <summary>
            /// 指定されたシーン名とカメラ名に対応するカメラを取得する
            /// </summary>
            /// <typeparam name="T">取得するカメラの型</typeparam>
            /// <param name="sceneName">シーン名</param>
            /// <param name="cameraName">カメラ名</param>
            /// <returns>指定された型のカメラへのポインタ, 見つからなかった場合はnullptr</returns>
            template<typename T>
            requires std::is_base_of_v<Component::Camera, T>
            [[nodiscard]] static my::observer_ptr<T> Find(std::string_view sceneName, const std::string& cameraName)
            {
                my::observer_ptr<CameraTable> cameras = FindCameraTable(sceneName);
                if (!cameras)
                {
                    return nullptr;
                }

                auto it = cameras->find(cameraName);
                if (it == cameras->end())
                {
                    return nullptr;
                }

                my::observer_ptr<Component::Camera> camera = it->second;
                if (!camera)
                {
                    return nullptr;
                }

#ifdef _DEBUG
                assert(dynamic_cast<T*>(camera.get()) != nullptr);
#endif

                my::observer_ptr<T> casted = static_cast<T*>(camera.get());
                return casted;
            }
        };
    }  // namespace Scene
}  // namespace Game