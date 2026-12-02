#include "PaperTrail.h"
#include <cstdlib>
#include <new>
#include <limits>

static Id made;
static Id freed;

void* operator new(std::size_t size) {
    void* memory = std::malloc(size == 0 ? 1 : size);
    if (memory == nullptr)
        throw std::bad_alloc();
    ++made;
    return memory;
}

void* operator new[](std::size_t size) {
    return ::operator new(size);
}

void* operator new(std::size_t size, std::align_val_t alignment) {
    std::size_t boundary = static_cast<std::size_t>(alignment);
    if (size == 0)
        size = 1;
    if (size > std::numeric_limits<std::size_t>::max() - (boundary - 1))
        throw std::bad_alloc();
    std::size_t rounded = ((size + boundary - 1) / boundary) * boundary;
    void* memory = std::aligned_alloc(boundary, rounded);
    if (memory == nullptr)
        throw std::bad_alloc();
    ++made;
    return memory;
}

void* operator new[](std::size_t size, std::align_val_t alignment) {
    return ::operator new(size, alignment);
}

void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    try {
        return ::operator new(size);
    } catch (const std::bad_alloc&) {
        return nullptr;
    }
}

void* operator new[](std::size_t size, const std::nothrow_t& tag) noexcept {
    return ::operator new(size, tag);
}

void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept {
    try {
        return ::operator new(size, alignment);
    } catch (const std::bad_alloc&) {
        return nullptr;
    }
}

void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t& tag) noexcept {
    return ::operator new(size, alignment, tag);
}

void operator delete(void* memory) noexcept {
    if (memory != nullptr) {
        ++freed;
        std::free(memory);
    }
}

void operator delete[](void* memory) noexcept { ::operator delete(memory); }
void operator delete(void* memory, std::size_t) noexcept { ::operator delete(memory); }
void operator delete[](void* memory, std::size_t) noexcept { ::operator delete(memory); }
void operator delete(void* memory, std::align_val_t) noexcept { ::operator delete(memory); }
void operator delete[](void* memory, std::align_val_t) noexcept { ::operator delete(memory); }
void operator delete(void* memory, std::size_t, std::align_val_t) noexcept { ::operator delete(memory); }
void operator delete[](void* memory, std::size_t, std::align_val_t) noexcept { ::operator delete(memory); }
void operator delete(void* memory, const std::nothrow_t&) noexcept { ::operator delete(memory); }
void operator delete[](void* memory, const std::nothrow_t&) noexcept { ::operator delete(memory); }
void operator delete(void* memory, std::align_val_t, const std::nothrow_t&) noexcept { ::operator delete(memory); }
void operator delete[](void* memory, std::align_val_t, const std::nothrow_t&) noexcept { ::operator delete(memory); }

int main(int argc, char* argv[]) {
    int status = 0;
    try {
        PaperTrail engine(std::cout);
        if (argc == 1)
            engine.run(std::cin, false);
        else if (argc == 2)
            status = engine.runFile(argv[1]) ? 0 : 1;
        else {
            std::cout << "error: usage: papertrail [script.txt]\n";
            status = 1;
        }
        if (engine.hasFailed())
            status = 1;
    } catch (const std::bad_alloc&) {
        std::cout << "error: out of memory\n";
        status = 1;
    }
    Id live = made - freed;
    std::cout << "allocations: " << made << " made, " << freed << " freed, " << live << " live\n";
    if (live != 0) {
        std::cout << "LEAK: " << live << " live allocations\n";
        return 1;
    }
    return status;
}
