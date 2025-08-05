#pragma once

// clang-format off
#include <intrin.h>
#include <windows.h>
// clang-format on

#include <expected>
#include <mutex>
#include <span>
#include <string>
#include <vector>

namespace chimera::core
{

    class JITAllocator
    {
    public:
        static JITAllocator& instance();

        [[nodiscard]] std::expected<void, std::string> initialize();
        [[nodiscard]] std::expected<void*, std::string> allocate_region(size_t size);
        [[nodiscard]] bool write_to_region(void* address, std::span<const uint8_t> data);
        [[nodiscard]] bool protect_region(void* address, size_t size, DWORD protection);

    private:
        struct Region
        {
            void* base_address;
            size_t size;
        };

        JITAllocator() = default;
        ~JITAllocator() = default;
        JITAllocator(const JITAllocator&) = delete;
        JITAllocator& operator=(const JITAllocator&) = delete;

        [[nodiscard]] std::expected<void*, std::string> find_app_domain();
        [[nodiscard]] std::expected<void*, std::string> follow_pointer_chain(void* app_domain);
        [[nodiscard]] std::expected<void*, std::string> find_allocation_function();

        void* scan_pattern(void* start, size_t size, const char* pattern, const char* mask);
        size_t get_module_size(HMODULE module);

        void* m_real_alloc = nullptr;
        void* m_heap_ptr = nullptr;
        std::vector<Region> m_regions;
        std::mutex m_alloc_mutex;
        std::mutex m_init_mutex;
        HMODULE m_clr_module = nullptr;
        bool m_initialized = false;
    };

} // namespace chimera::core
