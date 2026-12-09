#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

template <typename T>
class UniquePtr;

template <typename T>
class SharedPtr;

// **************** UniquePtr ***************
template <typename T>
class UniquePtr {
private:
    T* ptr_;

public:
    explicit UniquePtr(T* ptr = nullptr) noexcept : ptr_(ptr) {}

    ~UniquePtr() { delete ptr_; }

    // Запрет копирования
    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    // Перемещение
    UniquePtr(UniquePtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }
    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            delete ptr_;
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    // Подтипизация (перемещение U -> T)
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    UniquePtr(UniquePtr<U>&& other) noexcept : ptr_(other.release()) { }

    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    UniquePtr& operator=(UniquePtr<U>&& other) noexcept {
        reset(other.release());
        return *this;
    }

    // Доступ
    T& operator*() const { return *ptr_; }

    T* operator->() const noexcept { return ptr_; }

    T* get() const noexcept { return ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    // Передача указателя
    T* release() noexcept {
        T* tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    // Замена объекта
    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ != ptr) {
            delete ptr_;
            ptr_ = ptr;
        }
    }

    // Обмен указателями
    void swap(UniquePtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
    }

    template <typename U> friend class UniquePtr;
    template <typename U> friend class SharedPtr;
};

// **************** SharedPtr ***************
template <typename T>
class SharedPtr {
private:
    T* ptr_;
    std::size_t* ref_count_;

    // Логика освобождения памяти
    void release_current() noexcept {
        if (ref_count_ == nullptr) { return; }

        --(*ref_count_);
        if (*ref_count_ == 0) {
            delete ptr_;
            delete ref_count_;
        }
        ptr_ = nullptr;
        ref_count_ = nullptr;
    }

    // Вспомогательный конструктор: принимает уже готовый счётчик
    SharedPtr(T* ptr, std::size_t* rc) noexcept : ptr_(ptr), ref_count_(rc) { }

public:
    explicit SharedPtr(T* ptr = nullptr)
        : ptr_(ptr), ref_count_(ptr ? new std::size_t(1) : nullptr) { }

    ~SharedPtr() { release_current(); }

    // Копирование
    SharedPtr(const SharedPtr& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        if (ref_count_ != nullptr) {
            ++(*ref_count_);
        }
    }
    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (this == &other) { return *this; }

        if (other.ref_count_ != nullptr) {
            ++(*other.ref_count_);
        }

        release_current();

        ptr_ = other.ptr_;
        ref_count_ = other.ref_count_;

        return *this;
    }

    // Перемещение
    SharedPtr(SharedPtr&& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        other.ptr_ = nullptr;
        other.ref_count_ = nullptr;
    }
    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this == &other) { return *this; }

        release_current();

        ptr_ = other.ptr_;
        ref_count_ = other.ref_count_;

        other.ptr_ = nullptr;
        other.ref_count_ = nullptr;

        return *this;
    }

    // Подтипизация (копирование U -> T)
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    SharedPtr(const SharedPtr<U>& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        if (ref_count_ != nullptr) {
            ++(*ref_count_);
        }
    }

    // Подтипизация (перемещение U -> T)
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    SharedPtr(SharedPtr<U>&& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        other.ptr_ = nullptr;
        other.ref_count_ = nullptr;
    }

    // Передача владения из UniquePtr
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    explicit SharedPtr(UniquePtr<U>&& other) : ptr_(nullptr), ref_count_(nullptr) {
        U* raw = other.get();
        if (raw == nullptr) { return; }

        std::size_t* rc = new std::size_t(1);
        ptr_ = other.release();
        ref_count_ = rc;
    }

    // Доступ
    T& operator*() const { return *ptr_; }

    T* operator->() const noexcept { return ptr_; }

    T* get() const noexcept { return ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    std::size_t use_count() const noexcept {
        return ref_count_ == nullptr ? 0 : *ref_count_;
    }

    // Замена объекта
    void reset(T* ptr = nullptr) {
        if (ptr_ == ptr) { return; }

        std::size_t* new_rc = ptr ? new std::size_t(1) : nullptr;

        release_current();

        ptr_ = ptr;
        ref_count_ = new_rc;
    }

    // Обмен указателями
    void swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(ref_count_, other.ref_count_);
    }

    template <typename U> friend class SharedPtr;
};


// **************** UniquePtrArr ***************
template <typename T>
class UniquePtrArr {
private:
    T* ptr_;

public:
    explicit UniquePtrArr(T* ptr = nullptr) noexcept : ptr_(ptr) {}
    ~UniquePtrArr() { delete[] ptr_; }

    UniquePtrArr(const UniquePtrArr&) = delete;
    UniquePtrArr& operator=(const UniquePtrArr&) = delete;

    UniquePtrArr(UniquePtrArr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    UniquePtrArr& operator=(UniquePtrArr&& other) noexcept {
        if (this != &other) {
            delete[] ptr_;

            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }

        return *this;
    }

    // Подтипизация: перемещение U -> T
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    UniquePtrArr(UniquePtrArr<U>&& other) noexcept : ptr_(other.release()) { }

    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    UniquePtrArr& operator=(UniquePtrArr<U>&& other) noexcept {
        reset(other.release());
        return *this;
    }

    // Доступ
    T& operator[](std::size_t index) { return ptr_[index]; }

    const T& operator[](std::size_t index) const { return ptr_[index]; }

    T* get() const noexcept { return ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    // Передача указателя
    T* release() noexcept {
        T* tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    // Замена указателя
    void reset(T* ptr = nullptr) noexcept {
        if (ptr_ != ptr) {
            delete[] ptr_;
            ptr_ = ptr;
        }
    }

    // Обмен указателями
    void swap(UniquePtrArr& other) noexcept {
        std::swap(ptr_, other.ptr_);
    }

    template <typename U> friend class UniquePtrArr;
};

// **************** SharedPtrArr ***************
template <typename T>
class SharedPtrArr {
private:
    T* ptr_;
    std::size_t* ref_count_;

    void release_current() noexcept {
        if (ref_count_ == nullptr) { return; }

        --(*ref_count_);
        if (*ref_count_ == 0) {
            delete[] ptr_;
            delete ref_count_;
        }
        ptr_ = nullptr;
        ref_count_ = nullptr;
    }

public:
    explicit SharedPtrArr(T* ptr = nullptr)
        : ptr_(ptr), ref_count_(ptr ? new std::size_t(1) : nullptr) { }

    ~SharedPtrArr() { release_current(); }

    // Копирование
    SharedPtrArr(const SharedPtrArr& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        if (ref_count_ != nullptr) {
            ++(*ref_count_);
        }
    }
    SharedPtrArr& operator=(const SharedPtrArr& other) noexcept {
        if (this == &other) { return *this; }

        if (other.ref_count_ != nullptr) {
            ++(*other.ref_count_);
        }

        release_current();

        ptr_ = other.ptr_;
        ref_count_ = other.ref_count_;

        return *this;
    }

    // Перемещение
    SharedPtrArr(SharedPtrArr&& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        other.ptr_ = nullptr;
        other.ref_count_ = nullptr;
    }
    SharedPtrArr& operator=(SharedPtrArr&& other) noexcept {
        if (this == &other) { return *this; }

        release_current();

        ptr_ = other.ptr_;
        ref_count_ = other.ref_count_;

        other.ptr_ = nullptr;
        other.ref_count_ = nullptr;

        return *this;
    }

    // Подтипизация: копирование U -> T
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    SharedPtrArr(const SharedPtrArr<U>& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        if (ref_count_ != nullptr) {
            ++(*ref_count_);
        }
    }

    // Подтипизация: перемещение U -> T
    template <
        typename U,
        typename = typename std::enable_if<std::is_convertible<U*, T*>::value>::type
    >
    SharedPtrArr(SharedPtrArr<U>&& other) noexcept : ptr_(other.ptr_), ref_count_(other.ref_count_) {
        other.ptr_ = nullptr;
        other.ref_count_ = nullptr;
    }

    // Доступ
    T& operator[](std::size_t index) { return ptr_[index]; }

    const T& operator[](std::size_t index) const { return ptr_[index]; }

    T* get() const noexcept { return ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    std::size_t use_count() const noexcept {
        return ref_count_ == nullptr ? 0 : *ref_count_;
    }

    // Замена указателя
    void reset(T* ptr = nullptr) {
        if (ptr_ == ptr) { return; }

        std::size_t* new_rc = ptr ? new std::size_t(1) : nullptr;

        release_current();

        ptr_ = ptr;
        ref_count_ = new_rc;
    }

    // Обмен указателями
    void swap(SharedPtrArr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        std::swap(ref_count_, other.ref_count_);
    }

    template <typename U> friend class SharedPtrArr;
};
