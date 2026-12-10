#pragma once

#include "unique_ptr.h"

#include <cstddef>
#include <type_traits>
#include <utility>

// **************** SharedPtr control block ***************
struct SharedPtrControlBlock {
    std::size_t owners = 1;

    virtual ~SharedPtrControlBlock() = default;
};

// Блок для одиночного объекта
template <typename U>
struct SharedPtrObjectBlock : SharedPtrControlBlock {
    U* object;

    explicit SharedPtrObjectBlock(U* value) noexcept : object(value) {}

    ~SharedPtrObjectBlock() override { delete object; }
};

// Блок для массива
template <typename U>
struct SharedPtrArrayBlock : SharedPtrControlBlock {
    U* array;

    explicit SharedPtrArrayBlock(U* value) noexcept : array(value) {}

    ~SharedPtrArrayBlock() override { delete[] array; }
};

// **************** SharedPtrOwner ***************
class SharedPtrOwner {
protected:
    SharedPtrControlBlock* block_ = nullptr;

    SharedPtrOwner() = default;

    SharedPtrOwner(const SharedPtrOwner& other) noexcept : block_(other.block_) {
        if (block_ != nullptr) {
            ++block_->owners;
        }
    }

    SharedPtrOwner(SharedPtrOwner&& other) noexcept : block_(other.block_) {
        other.block_ = nullptr;
    }

    SharedPtrOwner& operator=(const SharedPtrOwner& other) noexcept {
        if (this == &other) { return *this; }
        if (other.block_ != nullptr) {
            ++other.block_->owners;
        }
        release_block();
        block_ = other.block_;
        return *this;
    }

    SharedPtrOwner& operator=(SharedPtrOwner&& other) noexcept {
        if (this == &other) { return *this; }
        release_block();
        block_ = other.block_;
        other.block_ = nullptr;
        return *this;
    }

    ~SharedPtrOwner() { release_block(); }

    void replace_block(SharedPtrControlBlock* replacement) noexcept {
        if (block_ == replacement) { return; }
        SharedPtrControlBlock* old = block_;
        block_ = replacement;
        if (old != nullptr && --old->owners == 0) {
            delete old;
        }
    }

    void swap_blocks(SharedPtrOwner& other) noexcept {
        std::swap(block_, other.block_);
    }

    std::size_t use_count_impl() const noexcept {
        return block_ == nullptr ? 0 : block_->owners;
    }

private:
    void release_block() noexcept {
        if (block_ != nullptr && --block_->owners == 0) {
            delete block_;
        }
        block_ = nullptr;
    }
};

// **************** SharedPtr<T> ***************
template <typename T>
class SharedPtr : public SharedPtrOwner {
private:
    using Element = std::remove_extent_t<T>;
    static constexpr bool is_array = std::is_array_v<T>;

    Element* ptr_ = nullptr;

    // Создать блок нужного типа (объект или массив)
    template <typename U>
    static SharedPtrControlBlock* make_block(U* value) {
        if (value == nullptr) { return nullptr; }
        try {
            if constexpr (is_array) {
                return new SharedPtrArrayBlock<U>(value);
            }
            else {
                return new SharedPtrObjectBlock<U>(value);
            }
        }
        catch (...) {
            if constexpr (is_array) { delete[] value; }
            else { delete value; }
            throw;
        }
    }

public:
    explicit SharedPtr(Element* ptr = nullptr) : ptr_(ptr), SharedPtrOwner() {
        try {
            block_ = make_block(ptr_);
        }
        catch (...) {
            ptr_ = nullptr;
            throw;
        }
    }

    ~SharedPtr() {
        ptr_ = nullptr;
    }

    // Копирование
    SharedPtr(const SharedPtr& other) noexcept
        : SharedPtrOwner(other), ptr_(other.ptr_) {
    }

    SharedPtr& operator=(const SharedPtr& other) noexcept {
        if (this == &other) { return *this; }
        SharedPtrOwner::operator=(other);
        ptr_ = other.ptr_;
        return *this;
    }

    // Перемещение
    SharedPtr(SharedPtr&& other) noexcept
        : SharedPtrOwner(std::move(other)), ptr_(other.ptr_) {
        other.ptr_ = nullptr;
    }

    SharedPtr& operator=(SharedPtr&& other) noexcept {
        if (this == &other) { return *this; }
        SharedPtrOwner::operator=(std::move(other));
        ptr_ = other.ptr_;
        other.ptr_ = nullptr;
        return *this;
    }

    // Подтипизация: копирование SharedPtr<U> -> SharedPtr<T>
    template <
        typename U,
        typename = std::enable_if_t<
        std::is_convertible_v<std::remove_extent_t<U>*, Element*>
        >
    >
    SharedPtr(const SharedPtr<U>& other) noexcept
        : SharedPtrOwner(other), ptr_(other.get()) { }

    // Подтипизация: перемещение SharedPtr<U>&& -> SharedPtr<T>
    template <
        typename U,
        typename = std::enable_if_t<
        std::is_convertible_v<std::remove_extent_t<U>*, Element*>
        >
    >
    SharedPtr(SharedPtr<U>&& other) noexcept
        : SharedPtrOwner(std::move(other)), ptr_(other.get()) {
        other.clear_pointer();
    }

    // Передача владения из UniquePtr<U>
    template <
        typename U,
        typename = std::enable_if_t<
        !is_array && std::is_convertible_v<U*, Element*>
        >
    >
    explicit SharedPtr(UniquePtr<U>&& other) : ptr_(nullptr), SharedPtrOwner() {
        U* raw = other.get();
        if (raw == nullptr) { return; }

        SharedPtrControlBlock* new_block = nullptr;
        try {
            new_block = new SharedPtrObjectBlock<U>(raw);
        }
        catch (...) {
            throw;
        }
        ptr_ = other.release();
        block_ = new_block;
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

    std::size_t use_count() const noexcept { return use_count_impl(); }

    // reset
    void reset(Element* ptr = nullptr) {
        if (ptr_ == ptr) { return; }

        SharedPtrControlBlock* new_block = make_block(ptr);

        ptr_ = ptr;
        replace_block(new_block);
    }

    // swap
    void swap(SharedPtr& other) noexcept {
        std::swap(ptr_, other.ptr_);
        swap_blocks(other);
    }

    // Вспомогательный метод для обнуления указателя при перемещении
    void clear_pointer() noexcept { ptr_ = nullptr; }
};