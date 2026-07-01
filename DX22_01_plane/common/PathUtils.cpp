// インクルード=================================================
#include "PathUtils.h"

namespace Common
{
    /// <summary>
    /// ファイルパスからディレクトリ部分を取得する関数
    /// </summary>
    /// <param name="path">ファイルパス</param>
    /// <returns>ディレクトリ部分のパス</returns>
    std::filesystem::path get_directory(const std::string& path)
    {
        return std::filesystem::path(path).parent_path();
    }

    /// <summary>
    /// ファイルパスからディレクトリ部分を取得する関数（std::u8string版）
    /// </summary>
    /// <param name="path">ファイルパス（UTF-8エンコードされた文字列）</param>
    /// <returns>ディレクトリ部分のパス</returns>
    std::filesystem::path get_directory(const std::u8string& path)
    {
        return std::filesystem::path(path).parent_path();
    }

    /// <summary>
    /// ファイルパスからディレクトリ部分を取得する関数（std::wstring版）
    /// </summary>
    /// <param name="path">ファイルパス（ワイド文字列）</param>
    /// <returns>ディレクトリ部分のパス</returns>
    std::filesystem::path get_directory(const std::wstring& path)
    {
        return std::filesystem::path(path).parent_path();
    }
}  // namespace Common