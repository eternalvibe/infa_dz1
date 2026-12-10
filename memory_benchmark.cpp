#include "unique_ptr.h"
#include "shared_ptr.h"
#include "memory_tracker.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

struct MemoryTestObject {
    std::uint64_t value;
    explicit MemoryTestObject(std::uint64_t v = 0) : value(v) {}
};

namespace {
    const std::size_t test_sizes[] = { 5, 10, 100, 1000, 10000, 100000, 1000000 };

    void print_header() {
        std::cout << std::left
            << std::setw(12) << "count"
            << std::setw(24) << "implementation"
            << std::right
            << std::setw(16) << "allocations"
            << std::setw(20) << "total_bytes"
            << std::setw(20) << "peak_bytes"
            << '\n';
        std::cout << std::string(92, '-') << '\n';
    }

    struct MemoryResult {
        std::size_t count;
        std::string implementation;
        std::size_t allocations;
        std::size_t total_bytes;
        std::size_t peak_bytes;
    };

    void write_memory_csv(const char* path, const std::vector<MemoryResult>& results) {
        std::ofstream csv(path);
        if (!csv) {
            std::cerr << "Не удалось открыть " << path << " для записи\n";
            return;
        }
        csv << "count,implementation,allocations,total_bytes,peak_bytes\n";
        for (const MemoryResult& r : results) {
            csv << r.count << ','
                << r.implementation << ','
                << r.allocations << ','
                << r.total_bytes << ','
                << r.peak_bytes << '\n';
        }
    }

    MemoryResult print_result(std::size_t count,
        const char* implementation,
        const MemoryStats& stats) {
        std::cout << std::left
            << std::setw(12) << count
            << std::setw(24) << implementation
            << std::right
            << std::setw(16) << stats.allocation_count
            << std::setw(20) << stats.total_allocated_bytes
            << std::setw(20) << stats.peak_bytes
            << '\n';
        return { count, implementation,
                 stats.allocation_count,
                 stats.total_allocated_bytes,
                 stats.peak_bytes };
    }

    // Проверка отсутствия утечек
    void check_no_leaks(std::size_t count, const char* implementation) {
        const MemoryStats after = get_memory_stats();
        if (after.current_bytes != 0) {
            std::cerr << "LEAK DETECTED: count=" << count
                << ", implementation=" << implementation
                << ", leaked_bytes=" << after.current_bytes << '\n';
        }
    }

    // Тесты
    MemoryResult test_raw(std::size_t count) {
        std::vector<MemoryTestObject*> objects(count, nullptr);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            objects[i] = new MemoryTestObject(i);
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "raw_pointer", stats);

        for (MemoryTestObject* pointer : objects) {
            delete pointer;
        }

        check_no_leaks(count, "raw_pointer");
        return result;
    }

    // Сценарий последовательного создания/удаления
    MemoryResult test_raw_sequential(std::size_t count) {
        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            MemoryTestObject* pointer = new MemoryTestObject(i);
            delete pointer;
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "raw_pointer_sequential", stats);

        check_no_leaks(count, "raw_pointer_sequential");
        return result;
    }

    MemoryResult test_custom_unique(std::size_t count) {
        std::vector<UniquePtr<MemoryTestObject>> objects;
        objects.reserve(count);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            objects.emplace_back(new MemoryTestObject(i));
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "custom_UniquePtr", stats);
        objects.clear();

        check_no_leaks(count, "custom_UniquePtr");
        return result;
    }

    MemoryResult test_std_unique(std::size_t count) {
        std::vector<std::unique_ptr<MemoryTestObject>> objects;
        objects.reserve(count);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            objects.emplace_back(new MemoryTestObject(i));
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "std_unique_ptr", stats);
        objects.clear();

        check_no_leaks(count, "std_unique_ptr");
        return result;
    }

    // Сценарий последовательного создания/удаления для UniquePtr
    MemoryResult test_custom_unique_sequential(std::size_t count) {
        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            UniquePtr<MemoryTestObject> pointer(new MemoryTestObject(i));
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "custom_UniquePtr_sequential", stats);

        check_no_leaks(count, "custom_UniquePtr_sequential");
        return result;
    }

    MemoryResult test_custom_shared(std::size_t count) {
        std::vector<SharedPtr<MemoryTestObject>> objects;
        objects.reserve(count);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            objects.emplace_back(new MemoryTestObject(i));
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "custom_SharedPtr", stats);
        objects.clear();

        check_no_leaks(count, "custom_SharedPtr");
        return result;
    }

    MemoryResult test_std_shared(std::size_t count) {
        std::vector<std::shared_ptr<MemoryTestObject>> objects;
        objects.reserve(count);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            objects.emplace_back(new MemoryTestObject(i));
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "std_shared_ptr", stats);
        objects.clear();

        check_no_leaks(count, "std_shared_ptr");
        return result;
    }

    // Копирование SharedPtr (все нули)
    MemoryResult test_custom_shared_copy(std::size_t count) {
        SharedPtr<MemoryTestObject> source(new MemoryTestObject(0));
        std::vector<SharedPtr<MemoryTestObject>> copies;
        copies.reserve(count);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            copies.emplace_back(source);
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "custom_SharedPtr_copy", stats);
        copies.clear();

        check_no_leaks(count, "custom_SharedPtr_copy");
        return result;
    }

    // Копирование std::shared_ptr (все нули)
    MemoryResult test_std_shared_copy(std::size_t count) {
        std::shared_ptr<MemoryTestObject> source(new MemoryTestObject(0));
        std::vector<std::shared_ptr<MemoryTestObject>> copies;
        copies.reserve(count);

        start_memory_tracking();
        for (std::size_t i = 0; i < count; ++i) {
            copies.emplace_back(source);
        }
        stop_memory_tracking();

        const MemoryStats stats = get_memory_stats();
        MemoryResult result = print_result(count, "std_shared_ptr_copy", stats);
        copies.clear();

        check_no_leaks(count, "std_shared_ptr_copy");
        return result;
    }
}

void run_memory_benchmarks() {

    print_header();

    std::vector<MemoryResult> csv_results;

    for (std::size_t count : test_sizes) {
        csv_results.push_back(test_raw(count));
        csv_results.push_back(test_raw_sequential(count));
        csv_results.push_back(test_custom_unique(count));
        csv_results.push_back(test_custom_unique_sequential(count));
        csv_results.push_back(test_std_unique(count));
        csv_results.push_back(test_custom_shared(count));
        csv_results.push_back(test_std_shared(count));
        csv_results.push_back(test_custom_shared_copy(count));
        csv_results.push_back(test_std_shared_copy(count));
        std::cout << std::string(92, '-') << '\n';
    }

    write_memory_csv("memory_benchmark.csv", csv_results);

}