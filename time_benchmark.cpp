#include "unique_ptr.h"
#include "shared_ptr.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <fstream>

struct TestObject {
    std::uint64_t value;
    explicit TestObject(std::uint64_t v = 0) : value(v) {}
};

// Защита от оптимизаций компилятора
volatile std::uint64_t benchmark_sink = 0;

void use_value(std::uint64_t value) {
    benchmark_sink = benchmark_sink + value;
}

using Clock = std::chrono::steady_clock;

struct Result {
    std::size_t count;
    std::string test;
    std::string implementation;
    double time_ms;
};

// Число повторений
std::size_t repetitions_for(std::size_t n) {
    if (n <= 10) return 10000;
    if (n <= 100) return 2000;
    if (n <= 1000) return 500;
    if (n <= 10000) return 100;
    if (n <= 100000) return 10;
    return 1;
}

// Среднее время одного запуска функции
template <typename Function>
double measure_ms(Function function, std::size_t repetitions) {
    function(); // Прогревочный запуск

    const auto start = Clock::now();
    for (std::size_t i = 0; i < repetitions; ++i) {
        function();
    }
    const auto finish = Clock::now();

    const std::chrono::duration<double, std::milli> elapsed = finish - start;
    return elapsed.count() / static_cast<double>(repetitions);
}

// 1. Обычный указатель
void test_raw(std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        TestObject* p = new TestObject(i);
        use_value(p->value);
        delete p;
    }
}

// 2. Собственный UniquePtr
void test_custom_unique(std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        UniquePtr<TestObject> p(new TestObject(i));
        use_value(p->value);
    }
}

// 3. STL unique_ptr
void test_std_unique(std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        std::unique_ptr<TestObject> p(new TestObject(i));
        use_value(p->value);
    }
}

// 4. Собственный SharedPtr: создание и удаление владельца
void test_custom_shared(std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        SharedPtr<TestObject> p(new TestObject(i));
        use_value(p->value);
    }
}

// 5. STL shared_ptr: создание и удаление владельца
void test_std_shared(std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        std::shared_ptr<TestObject> p(new TestObject(i));
        use_value(p->value);
    }
}

// 6. Копирование обычного указателя
void test_raw_copy(std::size_t n) {
    TestObject* source = new TestObject(42);
    for (std::size_t i = 0; i < n; ++i) {
        TestObject* copy = source;
        use_value(copy->value);
    }
    delete source;
}

// 7. Копирование собственного SharedPtr
void test_custom_shared_copy(std::size_t n) {
    SharedPtr<TestObject> source(new TestObject(42));
    for (std::size_t i = 0; i < n; ++i) {
        SharedPtr<TestObject> copy(source);
        use_value(copy->value);
    }
}

// 8. Копирование STL shared_ptr
void test_std_shared_copy(std::size_t n) {
    std::shared_ptr<TestObject> source(new TestObject(42));
    for (std::size_t i = 0; i < n; ++i) {
        std::shared_ptr<TestObject> copy(source);
        use_value(copy->value);
    }
}

void add_result(
    std::vector<Result>& results,
    std::size_t n,
    const std::string& test,
    const std::string& implementation,
    double time_ms
) {
    results.push_back({ n, test, implementation, time_ms });
}

template <typename Function>
void measure_and_add(
    std::vector<Result>& results,
    std::size_t n,
    const std::string& test,
    const std::string& implementation,
    Function function
) {
    const double time = measure_ms([=]() { function(n); }, repetitions_for(n));
    add_result(results, n, test, implementation, time);
}

// Запуск тестов
void run_time_benchmarks() {
    const std::vector<std::size_t> sizes = { 5, 10, 100, 1000, 10000, 100000, 1000000 };
    // const std::vector<std::size_t> sizes = { 10000000, 100000000 };

    std::cout << std::left
        << std::setw(12) << "count"
        << std::setw(20) << "test"
        << std::setw(25) << "implementation"
        << std::right << "time_ms\n";
    std::cout << std::string(70, '-') << '\n';

    std::vector<Result> all_results;

    for (std::size_t n : sizes) {
        std::vector<Result> results;

        measure_and_add(results, n, "create_destroy", "raw_pointer", test_raw);
        measure_and_add(results, n, "create_destroy", "custom_UniquePtr", test_custom_unique);
        measure_and_add(results, n, "create_destroy", "std_unique_ptr", test_std_unique);
        measure_and_add(results, n, "create_destroy", "custom_SharedPtr", test_custom_shared);
        measure_and_add(results, n, "create_destroy", "std_shared_ptr", test_std_shared);
        measure_and_add(results, n, "copy_owner", "raw_pointer", test_raw_copy);
        measure_and_add(results, n, "copy_owner", "custom_SharedPtr", test_custom_shared_copy);
        measure_and_add(results, n, "copy_owner", "std_shared_ptr", test_std_shared_copy);

        for (const Result& r : results) {
            std::cout << std::left
                << std::setw(12) << r.count
                << std::setw(20) << r.test
                << std::setw(25) << r.implementation
                << std::right << std::fixed << std::setprecision(6)
                << r.time_ms << '\n';
            all_results.push_back(r);
        }
        std::cout << std::string(70, '-') << '\n';
    }

    // Запись результатов в CSV для построения графиков (plot.py).
    std::ofstream csv("time_benchmark.csv");
    if (!csv) {
        std::cerr << "Не удалось открыть time_benchmark.csv для записи\n";
        return;
    }
    csv << "count,test,implementation,time_ms\n";
    for (const Result& r : all_results) {
        csv << r.count << ','
            << r.test << ','
            << r.implementation << ','
            << std::fixed << std::setprecision(9) << r.time_ms << '\n';
    }
}
