#include "chimera/core/allocator.hpp"

#include "chimera/clr/types.hpp"
#include "chimera/utils/logger.hpp"
#include "chimera/utils/scanner.hpp"

// clang-format off
#include <windows.h>
#include <psapi.h>
#include <cstring>
// clang-format on

namespace chimera::core
{

    JITAllocator& JITAllocator::instance()
    {
        static JITAllocator instance;
        return instance;
    }

    std::expected<void, std::string> JITAllocator::initialize()
    {
        std::lock_guard lock(m_init_mutex);
        if (m_initialized)
        {
            CHIMERA_LOG_DEBUG("JITAllocator already initialized");
            return {};
        }

        CHIMERA_LOG_INFO("Initializing JIT allocator...");

        m_clr_module = utils::ProcessUtils::get_clr_module();
        if (!m_clr_module)
        {
            CHIMERA_LOG_ERROR("CLR module not found");
            return std::unexpected("CLR module not found");
        }

        auto app_domain_result = find_app_domain();
        if (!app_domain_result)
        {
            CHIMERA_LOG_ERROR("Failed to find AppDomain: {}", app_domain_result.error());
            return std::unexpected(app_domain_result.error());
        }

        CHIMERA_LOG_SUCCESS("Found AppDomain at: {:#x}", reinterpret_cast<uintptr_t>(*app_domain_result));

        auto heap_result = follow_pointer_chain(*app_domain_result);
        if (!heap_result)
        {
            CHIMERA_LOG_ERROR("Failed to follow pointer chain: {}", heap_result.error());
            return std::unexpected(heap_result.error());
        }
        m_heap_ptr = *heap_result;

        CHIMERA_LOG_SUCCESS("Found LoaderHeap at: {:#x}", reinterpret_cast<uintptr_t>(m_heap_ptr));

        auto alloc_func_result = find_allocation_function();
        if (!alloc_func_result)
        {
            CHIMERA_LOG_ERROR("Failed to find allocation function: {}", alloc_func_result.error());
            return std::unexpected(alloc_func_result.error());
        }
        m_real_alloc = *alloc_func_result;

        CHIMERA_LOG_SUCCESS("Found RealAllocMemUnsafe_NoThrow at: {:#x}", reinterpret_cast<uintptr_t>(m_real_alloc));

        m_initialized = true;
        CHIMERA_LOG_SUCCESS("JIT allocator initialization complete!");
        return {};
    }

    std::expected<void*, std::string> JITAllocator::allocate_region(size_t size)
    {
        if (!m_initialized)
        {
            CHIMERA_LOG_ERROR("Allocator not initialized");
            return std::unexpected("Allocator not initialized");
        }

        std::lock_guard lock(m_alloc_mutex);

        CHIMERA_LOG_INFO("Allocating {} bytes via CLR JIT allocator", size);

        clr::TaggedMemAllocPtr alloc_result = {};
        auto alloc_func = reinterpret_cast<clr::RealAllocFunction>(m_real_alloc);
        alloc_func(static_cast<clr::LoaderHeap*>(m_heap_ptr), &alloc_result, size);
        void* result = alloc_result.mem;
        if (result)
        {
            m_regions.push_back({result, size});
            CHIMERA_LOG_SUCCESS("Allocated {} bytes at: {:#x}", size, reinterpret_cast<uintptr_t>(result));
            return result;
        }

        CHIMERA_LOG_ERROR("CLR allocation failed for {} bytes", size);
        return std::unexpected("Allocation failed");
    }

    bool JITAllocator::write_to_region(void* address, std::span<const uint8_t> data)
    {
        if (!address || data.empty())
        {
            CHIMERA_LOG_WARNING("Invalid address or empty data for write operation");
            return false;
        }

        DWORD old_protect;
        if (!VirtualProtect(address, data.size(), PAGE_EXECUTE_READWRITE, &old_protect))
        {
            CHIMERA_LOG_ERROR("Failed to change memory protection for write operation");
            return false;
        }

        std::memcpy(address, data.data(), data.size());
        FlushInstructionCache(GetCurrentProcess(), address, data.size());
        _mm_mfence();

        CHIMERA_LOG_SUCCESS("Successfully wrote {} bytes to address: {:#x}", data.size(), reinterpret_cast<uintptr_t>(address));
        return true;
    }

    bool JITAllocator::protect_region(void* address, size_t size, DWORD protection)
    {
        if (!address || size == 0)
        {
            CHIMERA_LOG_WARNING("Invalid address or size for protection operation");
            return false;
        }

        CHIMERA_LOG_DEBUG("Changing protection for {} bytes at {:#x} to {:#x}", size, reinterpret_cast<uintptr_t>(address), protection);

        DWORD old_protect;
        bool success = VirtualProtect(address, size, protection, &old_protect);

        if (success)
        {
            CHIMERA_LOG_SUCCESS("Protection changed successfully");
        }
        else
        {
            CHIMERA_LOG_ERROR("Failed to change memory protection");
        }

        return success;
    }

    std::expected<void*, std::string> JITAllocator::find_app_domain()
    {
        CHIMERA_LOG_DEBUG("Searching for AppDomain reference pattern...");

        // Pattern found on .NETCore.App\8.0.18\coreclr.dll
        // mov     pFieldMT, cs:?m_pTheAppDomain@AppDomain@@0PEAV1@EA
        const char* pattern = "\x48\x8B\x0D\x00\x00\x00\x00\x41\xB8\x00\x00\x00\x00\x48\x8B\xD0";
        const char* mask = "xxx????xx????xxx";

        auto instruction_addr = reinterpret_cast<uintptr_t>(scan_pattern(m_clr_module, get_module_size(m_clr_module), pattern, mask));

        if (!instruction_addr)
        {
            CHIMERA_LOG_ERROR("AppDomain reference signature not found in CLR module");
            return std::unexpected("AppDomain reference signature not found");
        }

        CHIMERA_LOG_SUCCESS("Found AppDomain pattern at: {:#x}", instruction_addr);

        auto relative_offset = *reinterpret_cast<int32_t*>(instruction_addr + 3);
        auto next_instruction = instruction_addr + 7;
        auto app_domain_ptr = reinterpret_cast<void**>(next_instruction + relative_offset);

        return *app_domain_ptr;
    }

    std::expected<void*, std::string> JITAllocator::follow_pointer_chain(void* app_domain)
    {
        auto root_assembly = *reinterpret_cast<clr::Assembly**>(reinterpret_cast<uintptr_t>(app_domain) + clr::offsets::AD_TO_ROOT_ASSEMBLY);
        if (!root_assembly)
        {
            CHIMERA_LOG_ERROR("Failed to get root assembly from AppDomain");
            return std::unexpected("Failed to get root assembly");
        }

        CHIMERA_LOG_SUCCESS("Found Root Assembly at: {:#x}", reinterpret_cast<uintptr_t>(root_assembly));

        auto loader_allocator = *reinterpret_cast<clr::LoaderAllocator**>(reinterpret_cast<uintptr_t>(root_assembly) + clr::offsets::ASSEMBLY_TO_ALLOCATOR);
        if (!loader_allocator)
        {
            CHIMERA_LOG_ERROR("Failed to get LoaderAllocator from Assembly");
            return std::unexpected("Failed to get LoaderAllocator");
        }

        CHIMERA_LOG_SUCCESS("Found LoaderAllocator at: {:#x}", reinterpret_cast<uintptr_t>(loader_allocator));

        auto loader_heap = *reinterpret_cast<clr::LoaderHeap**>(reinterpret_cast<uintptr_t>(loader_allocator) + clr::offsets::ALLOCATOR_TO_HEAP);
        if (!loader_heap)
        {
            CHIMERA_LOG_ERROR("Failed to get LoaderHeap from LoaderAllocator");
            return std::unexpected("Failed to get LoaderHeap");
        }

        return loader_heap;
    }

    std::expected<void*, std::string> JITAllocator::find_allocation_function()
    {
        CHIMERA_LOG_DEBUG("Searching for RealAllocMemUnsafe_NoThrow pattern...");

        // Pattern found on .NETCore.App\8.0.18\coreclr.dll
        // TaggedMemAllocPtr *__fastcall LoaderHeap::RealAllocMemUnsafe_NoThrow(LoaderHeap *this, TaggedMemAllocPtr *result, unsigned __int64 dwSize)
        const char* pattern = "\x48\x8B\xC4\x48\x89\x58\x00\x48\x89\x68\x00\x48\x89\x70\x00\x48\x89\x78\x00\x41\x56\x48\x83\xEC\x00\x4D\x8B\xF0\x48\x8B\xDA";
        const char* mask = "xxxxxx?xxx?xxx?xxx?xxxxx?xxxxxx";

        void* alloc_addr = scan_pattern(m_clr_module, get_module_size(m_clr_module), pattern, mask);
        if (!alloc_addr)
        {
            CHIMERA_LOG_ERROR("RealAllocMemUnsafe_NoThrow signature not found in CLR module");
            return std::unexpected("RealAllocMemUnsafe_NoThrow signature not found");
        }

        return alloc_addr;
    }

    void* JITAllocator::scan_pattern(void* start, size_t size, const char* pattern, const char* mask)
    {
        return utils::PatternScanner::scan(start, size, pattern, mask);
    }

    size_t JITAllocator::get_module_size(HMODULE module)
    {
        return utils::PatternScanner::get_module_size(module);
    }

} // namespace chimera::core
