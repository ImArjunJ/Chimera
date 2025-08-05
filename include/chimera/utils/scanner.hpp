#pragma once

// clang-format off
#include <windows.h>
// clang-format on

namespace chimera::utils
{

    class PatternScanner
    {
    public:
        static void* scan(void* start, size_t size, const char* pattern, const char* mask);
        static size_t get_module_size(HMODULE module);
    };

    class ProcessUtils
    {
    public:
        static HMODULE get_clr_module();
    };

} // namespace chimera::utils
