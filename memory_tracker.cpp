#include "memory_tracker.h"

#include <cstdlib>
#include <limits>
#include <new>

struct alignas(std::max_align_t) AllocationHeader {
    std::size_t size;
    bool tracked;
};

namespace {
    struct TrackerState {
        bool active = false;
        std::size_t allocation_count = 0;
        std::size_t total_allocated_bytes = 0;
        std::size_t current_bytes = 0;
        std::size_t peak_bytes = 0;
    } tracker;
}


void start_memory_tracking() noexcept {
    tracker.allocation_count = 0;
    tracker.total_allocated_bytes = 0;
    tracker.current_bytes = 0;
    tracker.peak_bytes = 0;
    tracker.active = true;
}

void stop_memory_tracking() noexcept {
    tracker.active = false;
}

MemoryStats get_memory_stats() noexcept {
    return {
        tracker.allocation_count,
        tracker.total_allocated_bytes,
        tracker.current_bytes,
        tracker.peak_bytes
    };
}

void* operator new(std::size_t size) {
    if (size == 0) { size = 1; }

    if (size > (std::numeric_limits<std::size_t>::max)() - sizeof(AllocationHeader)) {
        throw std::bad_alloc();
    }

    const std::size_t total_size = sizeof(AllocationHeader) + size;
    void* raw = std::malloc(total_size);
    if (raw == nullptr) { throw std::bad_alloc(); }

    auto* header = static_cast<AllocationHeader*>(raw);
    header->size = size;
    header->tracked = tracker.active;

    if (header->tracked) {
        ++tracker.allocation_count;
        tracker.total_allocated_bytes += size;
        tracker.current_bytes += size;
        if (tracker.current_bytes > tracker.peak_bytes) { tracker.peak_bytes = tracker.current_bytes; }
    }

    return static_cast<void*>(header + 1);
}

void operator delete(void* pointer) noexcept {
    if (pointer == nullptr) { return; }

    auto* header = static_cast<AllocationHeader*>(pointer) - 1;
    if (header->tracked) { tracker.current_bytes -= header->size; }
    std::free(header);
}

//// Все перегрузки для полноты покрытия
void* operator new[](std::size_t size) {
    return ::operator new(size);
}

void operator delete[](void* pointer) noexcept {
    ::operator delete(pointer);
}

// Sized delete
void operator delete(void* pointer, std::size_t) noexcept {
    ::operator delete(pointer);
}

void operator delete[](void* pointer, std::size_t) noexcept {
    ::operator delete[](pointer);
}

// Nothrow
void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    try {
        return ::operator new(size);
    }
    catch (...) {
        return nullptr;
    }
}

void* operator new[](std::size_t size, const std::nothrow_t&) noexcept {
    try {
        return ::operator new[](size);
    }
    catch (...) {
        return nullptr;
    }
}

void operator delete(void* pointer, const std::nothrow_t&) noexcept {
    ::operator delete(pointer);
}

void operator delete[](void* pointer, const std::nothrow_t&) noexcept {
    ::operator delete[](pointer);
}