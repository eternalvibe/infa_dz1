#pragma once

#include <cstddef>

struct MemoryStats {
    std::size_t allocation_count;
    std::size_t total_allocated_bytes;
    std::size_t current_bytes;
    std::size_t peak_bytes;
};

void start_memory_tracking() noexcept;
void stop_memory_tracking() noexcept;
MemoryStats get_memory_stats() noexcept;