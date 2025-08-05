# Chimera

Exploiting .NET CLR JIT environments.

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
