#pragma once

#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>

#include <assert.h>
#include <functional>
#include <locale.h>
#include <stdio.h>
#include <string>

#pragma warning(push)
#pragma warning(disable : 4005)

#pragma warning(pop)

#pragma comment(lib, "WinMM.Lib")

constexpr uint32_t SCREEN_WIDTH  = 1280;
constexpr uint32_t SCREEN_HEIGHT = 720;