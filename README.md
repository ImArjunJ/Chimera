# Chimera

Exploiting .NET CLR JIT environments.

[Explanation and Blogpost](https://arjunjuneja.com/blog/2025/08/08/chimera)

## Building

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Usage

### Basic Allocation

```cpp
auto& allocator = chimera::core::JITAllocator::instance();

if (auto init_result = allocator.initialize()) {
    if (auto region = allocator.allocate_region(1024)) {
        void* jit_memory = *region;
    }
}
```

