#pragma once

#include <memory>
#include <my/observer_ptr.h>
#include <unordered_map>

#include "MeshID.h"

namespace Graphics
{
    namespace Resources
    {
        class IMesh;

        /// <summary>
        /// メッシュの実データを格納するクラス
        /// </summary>
        class MeshContainer
        {
        public:
            // 追加と削除
            void AddMesh(MeshID id, std::unique_ptr<IMesh> mesh);
            void RemoveMesh(MeshID id);

            // 取得
            [[nodiscard]] my::observer_ptr<IMesh> FindMesh(MeshID id) const;

        private:
            std::unordered_map<MeshID, std::unique_ptr<IMesh>> m_storage;
        };
    }  // namespace Resources
}  // namespace Graphics