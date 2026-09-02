#pragma once

#include <my/type_info.h>

#define TYPE_INFO_1(ClassName)                                     \
                                                                   \
public:                                                            \
    static inline const my::type_info s_typeInfo;                  \
                                                                   \
public:                                                            \
    [[nodiscard]] virtual const my::type_info& GetTypeInfo() const \
    {                                                              \
        return ClassName::s_typeInfo;                              \
    }

#define TYPE_INFO_2(ClassName, ParentTypeInfo)                      \
                                                                    \
public:                                                             \
    static inline const my::type_info s_typeInfo {ParentTypeInfo};  \
                                                                    \
public:                                                             \
    [[nodiscard]] const my::type_info& GetTypeInfo() const override \
    {                                                               \
        return ClassName::s_typeInfo;                               \
    }

#define TYPE_INFO_SELECT(_1, _2, NAME, ...) NAME
#define EXPAND(x)                           x
#define TYPE_INFO(...)                      EXPAND(TYPE_INFO_SELECT(__VA_ARGS__, TYPE_INFO_2, TYPE_INFO_1, UNUSED)(__VA_ARGS__))