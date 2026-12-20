#pragma once

#include <my/type_info.h>
#include <string_view>

#define TYPE_INFO_1(ClassName)                                     \
                                                                   \
public:                                                            \
    static inline const my::type_info s_typeInfo;                  \
    static constexpr std::string_view s_typeName = #ClassName;     \
                                                                   \
public:                                                            \
    [[nodiscard]] virtual const my::type_info& GetTypeInfo() const \
    {                                                              \
        return ClassName::s_typeInfo;                              \
    }                                                              \
    [[nodiscard]] virtual std::string_view GetTypeName() const     \
    {                                                              \
        return ClassName::s_typeName;                              \
    }

#define TYPE_INFO_2(ClassName, ParentTypeInfo)                      \
                                                                    \
public:                                                             \
    static inline const my::type_info s_typeInfo {ParentTypeInfo};  \
    static constexpr std::string_view s_typeName = #ClassName;      \
                                                                    \
public:                                                             \
    [[nodiscard]] const my::type_info& GetTypeInfo() const override \
    {                                                               \
        return ClassName::s_typeInfo;                               \
    }                                                               \
    [[nodiscard]] std::string_view GetTypeName() const override     \
    {                                                               \
        return ClassName::s_typeName;                               \
    }

#define TYPE_INFO_SELECT(_1, _2, NAME, ...) NAME
#define EXPAND(x)                           x
#define TYPE_INFO(...)                      EXPAND(TYPE_INFO_SELECT(__VA_ARGS__, TYPE_INFO_2, TYPE_INFO_1, UNUSED)(__VA_ARGS__))