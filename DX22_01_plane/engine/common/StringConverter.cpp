// インクルード=================================================
#include "StringConverter.h"
#include <Windows.h>

#include <filesystem>

namespace Common
{
    /// <summary>
    /// ワイド文字（utf-16）をマルチバイト文字（S-JIS）に変換する
    /// </summary>
    /// <param name="src">変換元のワイド文字列</param>
    /// <returns>変換後のマルチバイト文字列</returns>
    std::string wide_to_multi_winapi(std::wstring const& src)
    {
        auto const dest_size = ::WideCharToMultiByte(CP_ACP, 0U, src.data(), -1, nullptr, 0, nullptr, nullptr);
        std::vector<char> dest(dest_size, '\0');
        if (::WideCharToMultiByte(CP_ACP,
                                  0U,
                                  src.data(),
                                  -1,
                                  dest.data(),
                                  static_cast<int>(dest.size()),
                                  nullptr,
                                  nullptr)
            == 0)
        {
            throw std::system_error {static_cast<int>(::GetLastError()), std::system_category()};
        }
        dest.resize(std::char_traits<char>::length(dest.data()));
        dest.shrink_to_fit();
        return std::string(dest.begin(), dest.end());
    }

    /// <summary>
    /// （UTF-8）文字列をワイド文字（UTF-16）に変換する
    /// </summary>
    /// <param name="src">変換元の（UTF-8）文字列</param>
    /// <returns>変換後のワイド文字列</returns>
    std::wstring utf8_to_wide_winapi(std::string const& src)
    {
        auto const dest_size = ::MultiByteToWideChar(CP_UTF8,  // ソース側がUTF-8
                                                     0U,
                                                     src.data(),
                                                     -1,
                                                     nullptr,
                                                     0U);
        std::vector<wchar_t> dest(dest_size, L'\0');
        if (::MultiByteToWideChar(CP_UTF8, 0U, src.data(), -1, dest.data(), static_cast<int>(dest.size())) == 0)
        {
            throw std::system_error {static_cast<int>(::GetLastError()), std::system_category()};
        }
        dest.resize(std::char_traits<wchar_t>::length(dest.data()));
        dest.shrink_to_fit();
        return std::wstring(dest.begin(), dest.end());
    }

    /// <summary>
    /// （UTF-8）文字列をマルチバイト文字（S-JIS）に変換する
    /// </summary>
    /// <param name="src">変換元の（UTF-8）文字列</param>
    /// <returns>変換後のマルチバイト文字列</returns>
    std::string utf8_to_multi_winapi(std::string const& src)
    {
        auto const wide = utf8_to_wide_winapi(src);
        return wide_to_multi_winapi(wide);
    }
}  // namespace Common
