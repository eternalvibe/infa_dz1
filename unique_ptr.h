#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

template <typename T>
class UniquePtr {
private:
    using Element = std::remove_extent_t<T>;
    static constexpr bool is_array = std::is_array_v<T>;

    Element* ptr_ = nullptr;

    void destroy() noexcept {
        if constexpr (is_array) {
            delete[] ptr_;
        }
        else {
            delete ptr_;
        }
        ptr_ = nullptr;
    }

public:
    explicit UniquePtr(Element* ptr = nullptr) noexcept : ptr_(ptr) {}

    ~UniquePtr() { destroy(); }

    // Запрет копирования
    UniquePtr(const UniquePtr&) = delete;
    UniquePtr& operator=(const UniquePtr&) = delete;

    // Перемещение
    UniquePtr(UniquePtr&& other) noexcept : ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (this != &other) {
            destroy();
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    // Подтипизация (перемещение UniquePtr<U> -> UniquePtr<T>)
    template <
        typename U,
        typename = std::enable_if_t<
        std::is_convertible_v<std::remove_extent_t<U>*, Element*>
        >
    >
    UniquePtr(UniquePtr<U>&& other) noexcept : ptr_(other.release()) {}

    template <
        typename U,
        typename = std::enable_if_t<
        std::is_convertible_v<std::remove_extent_t<U>*, Element*>
        >
    >
    UniquePtr& operator=(UniquePtr<U>&& other) noexcept {
        reset(other.release());
        return *this;
    }

    // Доступ
    template <typename U = T, typename = std::enable_if_t<!std::is_array_v<U>>>
    Element& operator*() const { return *ptr_; }

    template <typename U = T, typename = std::enable_if_t<!std::is_array_v<U>>>
    Element* operator->() const noexcept { return ptr_; }


    template <typename U = T, typename = std::enable_if_t<std::is_array_v<U>>>
    Element& operator[](std::size_t index) { return ptr_[index]; }

    template <typename U = T, typename = std::enable_if_t<std::is_array_v<U>>>
    const Element& operator[](std::size_t index) const { return ptr_[index]; }

    Element* get() const noexcept { return ptr_; }

    explicit operator bool() const noexcept { return ptr_ != nullptr; }

    // Передача указателя
    Element* release() noexcept {
        Element* tmp = ptr_;
        ptr_ = nullptr;
        return tmp;
    }

    // Замена ресурса
    void reset(Element* ptr = nullptr) noexcept {
        if (ptr_ != ptr) {
            destroy();
            ptr_ = ptr;
        }
    }

    // Обмен указателями
    void swap(UniquePtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
    }
};