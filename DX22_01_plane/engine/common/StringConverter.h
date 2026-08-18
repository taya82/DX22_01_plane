#pragma once
#include <string>

namespace Common
{
    std::string WideToMultiWinApi(std::wstring const& src);
    std::wstring Utf8ToWideWinApi(std::string const& src);
    std::string Utf8ToMultiWinApi(std::string const& src);
};  // namespace Common
