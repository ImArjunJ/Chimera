#include "chimera/utils/scanner.hpp"

#include "chimera/utils/logger.hpp"


// clang-format off
#include <windows.h>
#include <psapi.h>
#include <cstring>
// clang-format on

namespace chimera::utils
{

    void* PatternScanner::scan(void* start, size_t size, const char* pattern, const char* mask)
    {
        const size_t pattern_len = std::strlen(mask);
        const auto start_bytes = static_cast<unsigned char*>(start);

        for (size_t i = 0; i <= size - pattern_len; ++i)
        {
            bool found = true;
            for (size_t j = 0; j < pattern_len; ++j)
            {
                if (mask[j] == 'x' && start_bytes[i + j] != static_cast<unsigned char>(pattern[j]))
                {
                    found = false;
                    break;
                }
            }
            if (found)
            {
                return start_bytes + i;
            }
        }
        return nullptr;
    }

    size_t PatternScanner::get_module_size(HMODULE module)
    {
        MODULEINFO mod_info;
        GetModuleInformation(GetCurrentProcess(), module, &mod_info, sizeof(mod_info));
        return mod_info.SizeOfImage;
    }

    HMODULE ProcessUtils::get_clr_module()
    {
        CHIMERA_LOG_DEBUG("Searching for CLR module...");

        if (auto clr = GetModuleHandleA("clr.dll"))
        {
            CHIMERA_LOG_SUCCESS("Found clr.dll at: {:#x}", reinterpret_cast<uintptr_t>(clr));
            return clr;
        }

        if (auto coreclr = GetModuleHandleA("coreclr.dll"))
        {
            CHIMERA_LOG_SUCCESS("Found coreclr.dll at: {:#x}", reinterpret_cast<uintptr_t>(coreclr));
            return coreclr;
        }

        CHIMERA_LOG_WARNING("No CLR module found (neither clr.dll nor coreclr.dll)");
        return nullptr;
    }

} // namespace chimera::utils
