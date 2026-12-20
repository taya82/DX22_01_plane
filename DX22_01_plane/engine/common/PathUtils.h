#pragma once

#include <filesystem>
#include <string>

namespace Common
{
    // ディレクトリを取得する関数
    std::filesystem::path GetDirectory(const std::string& path);
    std::filesystem::path GetDirectory(const std::u8string& path);
    std::filesystem::path GetDirectory(const std::wstring& path);
}  // namespace Common