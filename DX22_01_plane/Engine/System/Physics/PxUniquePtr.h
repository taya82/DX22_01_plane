#pragma once

#include <memory>

namespace System
{
    namespace Physics
    {
        struct PxDeleter
        {
            template<typename T>
            void operator()(T* ptr) const noexcept
            {
                if (ptr)
                {
                    ptr->release();
                }
            }
        };

        template<typename T>
        using PxUniquePtr = std::unique_ptr<T, PxDeleter>;
    }  // namespace Physics
}  // namespace System