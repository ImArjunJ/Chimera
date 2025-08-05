#pragma once

#include <cstdint>

namespace chimera::clr
{

    struct AppDomain;
    struct Assembly;
    struct LoaderAllocator;
    struct LoaderHeap;

    struct TaggedMemAllocPtr
    {
        void* mem;
        size_t requested_size;
        void* heap;
        size_t extra;
    };

    using RealAllocFunction = TaggedMemAllocPtr*(__fastcall*) (LoaderHeap* heap, TaggedMemAllocPtr* result, size_t size);

    namespace offsets
    {
        constexpr uintptr_t AD_TO_ROOT_ASSEMBLY = 0x590;
        constexpr uintptr_t ASSEMBLY_TO_ALLOCATOR = 0x38;
        constexpr uintptr_t ALLOCATOR_TO_HEAP = 0x338;
    } // namespace offsets

} // namespace chimera::clr
