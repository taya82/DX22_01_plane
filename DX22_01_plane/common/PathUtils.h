#pragma once

#include <filesystem>
#include <string>

namespace Common
{
    // ディレクトリを取得する関数
    std::filesystem::path get_directory(const std::string& path);
    std::filesystem::path get_directory(const std::u8string& path);
    std::filesystem::path get_directory(const std::wstring& path);
}  // namespace Common