#pragma once

#if defined(__EMSCRIPTEN__)
#define PRETOP_PLATFORM_WEB
#elif defined(_WIN32)
#define PRETOP_PLATFORM_WINDOWS
#elif defined(__linux__)
#define PRETOP_PLATFORM_LINUX
#elif defined(__APPLE__) && defined(__MACH__)
#define PRETOP_PLATFORM_MACOS
#else
#error Unsupported platform
#endif
