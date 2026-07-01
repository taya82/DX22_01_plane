#pragma once

namespace Common
{
    /// <summary>
    /// コピー禁止クラス
    /// </summary>
    class NonCopyable
    {
    public:
        NonCopyable()                              = default;
        NonCopyable(const NonCopyable&)            = delete;
        NonCopyable& operator=(const NonCopyable&) = delete;
    };
}  // namespace Common
