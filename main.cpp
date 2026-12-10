#include <iostream>
#include <clocale>
#include <limits>

#include "unique_ptr.h"
#include "shared_ptr.h"

void run_functional_tests();
void run_time_benchmarks();
void run_memory_benchmarks();

int main() {
    std::setlocale(LC_ALL, "Russian");

    int choice = 0;

    while (true) {
        std::cout << "\nВыберите режим работы:\n"
            << "1 - Функциональные тесты\n"
            << "2 - Замер времени\n"
            << "3 - Замер памяти\n"
            << "0 - Выход\n"
            << "Ваш выбор: ";

        if (!(std::cin >> choice)) {
            std::cout << "Ошибка: введите корректное число.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) {
            std::cout << "Выход из программы.\n";
            break;
        }

        switch (choice) {
        case 1:
            std::cout << "\n=== Функциональные тесты ===\n";
            run_functional_tests();
            break;

        case 2:
            std::cout << "\n=== Замер времени ===\n";
            run_time_benchmarks();
            break;

        case 3:
            std::cout << "\n=== Замер памяти ===\n";
            run_memory_benchmarks();
            break;

        default:
            std::cout << "\nНеизвестный пункт меню. Выберите от 0 до 3.\n";
            break;
        }
    }

    return 0;
}