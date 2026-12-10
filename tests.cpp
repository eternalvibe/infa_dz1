#include <cassert>
#include <iostream>
#include <memory>

#include "unique_ptr.h"
#include "shared_ptr.h"

// **************** Вспомогательные типы ***************
struct Base {
    virtual ~Base() = default;

    virtual int get_value() const { return 0; }
};

struct Derived : Base {
    explicit Derived(int value) : value(value) {}

    int get_value() const override { return value; }

    int value;
};

struct Tracker {
    static int alive_count;

    explicit Tracker(int value) : value(value) { ++alive_count; }

    ~Tracker() { --alive_count; }

    int value;
};

int Tracker::alive_count = 0;


// **************** UniquePtr ***************
void test_unique_ptr_creation() {
    assert(Tracker::alive_count == 0);

    {
        UniquePtr<Tracker> ptr(new Tracker(42));

        assert(ptr);
        assert(ptr.get() != nullptr);
        assert(ptr->value == 42);
        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_unique_ptr_move_constructor() {
    {
        UniquePtr<Tracker> first(new Tracker(10));

        UniquePtr<Tracker> second(std::move(first));

        assert(!first);
        assert(second);
        assert(second->value == 10);
        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_unique_ptr_move_assignment() {
    {
        UniquePtr<Tracker> first(new Tracker(10));
        UniquePtr<Tracker> second(new Tracker(20));

        second = std::move(first);

        assert(!first);
        assert(second);
        assert(second->value == 10);
        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_unique_ptr_release() {
    {
        UniquePtr<Tracker> ptr(new Tracker(100));

        Tracker* raw = ptr.release();

        assert(!ptr);
        assert(raw != nullptr);
        assert(raw->value == 100);
        assert(Tracker::alive_count == 1);

        delete raw;

        assert(Tracker::alive_count == 0);
    }
}

void test_unique_ptr_reset() {
    {
        UniquePtr<Tracker> ptr(new Tracker(10));

        assert(Tracker::alive_count == 1);

        ptr.reset(new Tracker(20));

        assert(Tracker::alive_count == 1);
        assert(ptr->value == 20);

        ptr.reset();

        assert(!ptr);
        assert(Tracker::alive_count == 0);
    }
}

void test_unique_ptr_polymorphism() {
    {
        UniquePtr<Derived> derived(new Derived(123));

        UniquePtr<Base> base(std::move(derived));

        assert(!derived);
        assert(base);
        assert(base->get_value() == 123);
    }

    assert(Tracker::alive_count == 0);
}


// **************** SharedPtr ***************
void test_shared_ptr_creation() {
    assert(Tracker::alive_count == 0);

    {
        SharedPtr<Tracker> ptr(new Tracker(42));

        assert(ptr);
        assert(ptr->value == 42);
        assert(ptr.use_count() == 1);
        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_shared_ptr_copy() {
    {
        SharedPtr<Tracker> first(new Tracker(42));

        assert(first.use_count() == 1);

        {
            SharedPtr<Tracker> second(first);

            assert(first.use_count() == 2);
            assert(second.use_count() == 2);
            assert(first.get() == second.get());
            assert(Tracker::alive_count == 1);
        }

        assert(first.use_count() == 1);
        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_shared_ptr_copy_assignment() {
    {
        SharedPtr<Tracker> first(new Tracker(10));
        SharedPtr<Tracker> second(new Tracker(20));

        assert(Tracker::alive_count == 2);

        second = first;

        assert(second.get() == first.get());
        assert(second.use_count() == 2);
        assert(first.use_count() == 2);

        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_shared_ptr_self_assignment() {
    {
        SharedPtr<Tracker> ptr(new Tracker(42));

        ptr = ptr;

        assert(ptr);
        assert(ptr->value == 42);
        assert(ptr.use_count() == 1);
        assert(Tracker::alive_count == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_shared_ptr_move() {
    {
        SharedPtr<Tracker> first(new Tracker(42));

        SharedPtr<Tracker> second(std::move(first));

        assert(!first);
        assert(second);
        assert(second->value == 42);
        assert(second.use_count() == 1);
    }

    assert(Tracker::alive_count == 0);
}

void test_shared_ptr_reset() {
    {
        SharedPtr<Tracker> first(new Tracker(10));
        SharedPtr<Tracker> second = first;

        assert(first.use_count() == 2);
        assert(Tracker::alive_count == 1);

        first.reset();

        assert(!first);
        assert(second);
        assert(second.use_count() == 1);
        assert(Tracker::alive_count == 1);

        second.reset();

        assert(!second);
        assert(Tracker::alive_count == 0);
    }
}

void test_shared_ptr_polymorphism() {
    {
        SharedPtr<Derived> derived(new Derived(123));

        SharedPtr<Base> base(derived);

        assert(derived.use_count() == 2);
        assert(base.use_count() == 2);
        assert(base->get_value() == 123);
    }
}

void test_unique_to_shared() {
    {
        UniquePtr<Derived> unique(new Derived(777));

        SharedPtr<Base> shared(std::move(unique));

        assert(!unique);
        assert(shared);
        assert(shared.use_count() == 1);
        assert(shared->get_value() == 777);
    }
}


// **************** UniquePtr<T[]> ***************
void test_unique_ptr_array() {
    assert(Tracker::alive_count == 0);

    {
        UniquePtr<Tracker[]> arr(new Tracker[5]{
            Tracker(1),
            Tracker(2),
            Tracker(3),
            Tracker(4),
            Tracker(5)
            });

        assert(arr);
        assert(arr[0].value == 1);
        assert(arr[2].value == 3);
        assert(arr[4].value == 5);
    }

    assert(Tracker::alive_count == 0);
}

void test_unique_ptr_array_move() {
    {
        UniquePtr<int[]> first(new int[3]);

        first[0] = 10;
        first[1] = 20;
        first[2] = 30;

        UniquePtr<int[]> second(std::move(first));

        assert(!first);
        assert(second);

        assert(second[0] == 10);
        assert(second[1] == 20);
        assert(second[2] == 30);
    }
}

void test_unique_ptr_array_reset() {
    {
        UniquePtr<int[]> arr(new int[3]);

        arr[0] = 1;
        arr[1] = 2;
        arr[2] = 3;

        arr.reset(new int[2]);

        arr[0] = 10;
        arr[1] = 20;

        assert(arr[0] == 10);
        assert(arr[1] == 20);
    }
}

// **************** SharedPtr<T[]> ***************
void test_shared_ptr_array() {
    {
        SharedPtr<int[]> first(new int[3]);

        first[0] = 100;
        first[1] = 200;
        first[2] = 300;

        SharedPtr<int[]> second = first;

        assert(first.use_count() == 2);
        assert(second.use_count() == 2);

        assert(second[0] == 100);
        assert(second[1] == 200);
        assert(second[2] == 300);
    }
}

void test_shared_ptr_array_reset() {
    {
        SharedPtr<int[]> first(new int[3]);

        first[0] = 1;

        SharedPtr<int[]> second = first;

        first.reset();

        assert(!first);
        assert(second);
        assert(second.use_count() == 1);
        assert(second[0] == 1);
    }
}

// **************** Подтипизация массивов ***************
struct BaseArr {
    virtual ~BaseArr() = default;
    int base_value = 0;
};

struct DerivedArr : BaseArr {
    int derived_value = 0;
};

void test_unique_ptr_array_polymorphism() {
    {
        UniquePtr<DerivedArr[]> derived(new DerivedArr[3]);
        derived[0].derived_value = 10;
        derived[1].derived_value = 20;
        derived[2].derived_value = 30;

        DerivedArr* original = derived.get();

        UniquePtr<BaseArr[]> base(std::move(derived));

        assert(!derived);
        assert(base);
        assert(base.get() == static_cast<BaseArr*>(original));
    }
}

void test_shared_ptr_array_polymorphism_copy() {
    {
        SharedPtr<DerivedArr[]> derived(new DerivedArr[2]);
        derived[0].derived_value = 1;

        SharedPtr<BaseArr[]> base(derived);

        assert(derived.use_count() == 2);
        assert(base.use_count() == 2);
        assert(base.get() == derived.get());
    }
}

void test_shared_ptr_array_polymorphism_move() {
    {
        SharedPtr<DerivedArr[]> derived(new DerivedArr[2]);

        SharedPtr<BaseArr[]> base(std::move(derived));

        assert(!derived);
        assert(derived.use_count() == 0);
        assert(base);
        assert(base.use_count() == 1);
    }
}

void test_unique_ptr_array_polymorphism_assignment() {
    {
        UniquePtr<DerivedArr[]> derived(new DerivedArr[2]);
        UniquePtr<BaseArr[]> base;

        base = std::move(derived);

        assert(!derived);
        assert(base);
    }
}

void test_shared_ptr_array_polymorphism_assignment() {
    {
        SharedPtr<DerivedArr[]> derived(new DerivedArr[2]);
        SharedPtr<BaseArr[]> base;

        base = derived;

        assert(derived.use_count() == 2);
        assert(base.use_count() == 2);

        base = std::move(derived);

        assert(!derived);
        assert(base.use_count() == 1);
    }
}

// **************** Запуск ***************
void run_functional_tests() {
    std::cout << "Запуск функциональных тестов...\n";

    test_unique_ptr_creation();
    test_unique_ptr_move_constructor();
    test_unique_ptr_move_assignment();
    test_unique_ptr_release();
    test_unique_ptr_reset();
    test_unique_ptr_polymorphism();

    test_shared_ptr_creation();
    test_shared_ptr_copy();
    test_shared_ptr_copy_assignment();
    test_shared_ptr_self_assignment();
    test_shared_ptr_move();
    test_shared_ptr_reset();
    test_shared_ptr_polymorphism();
    test_unique_to_shared();

    test_unique_ptr_array();
    test_unique_ptr_array_move();
    test_unique_ptr_array_reset();

    test_shared_ptr_array();
    test_shared_ptr_array_reset();

    test_unique_ptr_array_polymorphism();
    test_shared_ptr_array_polymorphism_copy();
    test_shared_ptr_array_polymorphism_move();
    test_unique_ptr_array_polymorphism_assignment();
    test_shared_ptr_array_polymorphism_assignment();

    std::cout << "Все функциональные тесты пройдены.\n\n";

}