#pragma once
#include <string>

namespace Common
{
    std::string wide_to_multi_winapi(std::wstring const& src);
    std::wstring utf8_to_wide_winapi(std::string const& src);
    std::string utf8_to_multi_winapi(std::string const& src);
};  // namespace Common