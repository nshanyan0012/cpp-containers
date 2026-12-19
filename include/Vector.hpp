#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

namespace ctr {

// A dynamic array similar to std::vector<T>.
//  - Raw memory is allocated separately from object construction
//    (operator new + placement new), so capacity can exceed size.
//  - Implements the rule of five, move semantics and the strong exception
//    guarantee for growth (elements are moved only if the move is noexcept).
//  - Random-access iterators make it work with <algorithm>.
template <typename T>
class Vector {
public:
    using value_type      = T;
    using size_type       = std::size_t;
    using reference       = T&;
    using const_reference = const T&;
    using iterator        = T*;
    using const_iterator  = const T*;

    Vector() noexcept = default;

    explicit Vector(size_type count, const T& value = T()) {
        reserve(count);
        for (size_type i = 0; i < count; ++i) push_back(value);
    }

    Vector(std::initializer_list<T> init) {
        reserve(init.size());
        for (const auto& v : init) push_back(v);
    }

    // ---- rule of five ----
    Vector(const Vector& other) {
        reserve(other.size_);
        for (const auto& v : other) push_back(v);
    }

    Vector(Vector&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0)) {}

    Vector& operator=(const Vector& other) {
        if (this != &other) {
            Vector copy(other);   // copy-and-swap: strong exception guarantee
            swap(copy);
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this != &other) {
            Vector tmp(std::move(other));
            swap(tmp);
        }
        return *this;
    }

    ~Vector() {
        clear();
        ::operator delete(data_);
    }

    // ---- element access ----
    reference       operator[](size_type i)       noexcept { return data_[i]; }
    const_reference operator[](size_type i) const noexcept { return data_[i]; }

    reference at(size_type i) {
        if (i >= size_) throw std::out_of_range("Vector::at");
        return data_[i];
    }
    const_reference at(size_type i) const {
        if (i >= size_) throw std::out_of_range("Vector::at");
        return data_[i];
    }

    reference front() { return data_[0]; }
    reference back()  { return data_[size_ - 1]; }
    T*        data()  noexcept { return data_; }

    // ---- iterators ----
    iterator       begin()        noexcept { return data_; }
    iterator       end()          noexcept { return data_ + size_; }
    const_iterator begin()  const noexcept { return data_; }
    const_iterator end()    const noexcept { return data_ + size_; }
    const_iterator cbegin() const noexcept { return data_; }
    const_iterator cend()   const noexcept { return data_ + size_; }

    // ---- capacity ----
    bool      empty()    const noexcept { return size_ == 0; }
    size_type size()     const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }

    void reserve(size_type newCap) {
        if (newCap <= capacity_) return;
        T* newData = static_cast<T*>(::operator new(newCap * sizeof(T)));
        size_type constructed = 0;
        try {
            for (; constructed < size_; ++constructed)
                ::new (newData + constructed) T(std::move_if_noexcept(data_[constructed]));
        } catch (...) {
            std::destroy_n(newData, constructed);
            ::operator delete(newData);
            throw;
        }
        std::destroy_n(data_, size_);
        ::operator delete(data_);
        data_ = newData;
        capacity_ = newCap;
    }

    void shrink_to_fit() {
        if (capacity_ == size_) return;
        Vector tmp;
        tmp.reserve(size_);
        for (auto& v : *this) tmp.push_back(std::move_if_noexcept(v));
        swap(tmp);
    }

    // ---- modifiers ----
    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value)      { emplace_back(std::move(value)); }

    template <typename... Args>
    reference emplace_back(Args&&... args) {
        if (size_ == capacity_) {
            // Construct first: args may refer to an element of this vector.
            T tmp(std::forward<Args>(args)...);
            reserve(capacity_ == 0 ? 1 : capacity_ * 2);
            ::new (data_ + size_) T(std::move(tmp));
        } else {
            ::new (data_ + size_) T(std::forward<Args>(args)...);
        }
        return data_[size_++];
    }

    void pop_back() {
        if (empty()) throw std::out_of_range("Vector::pop_back on empty vector");
        std::destroy_at(data_ + --size_);
    }

    iterator erase(const_iterator pos) {
        const auto idx = static_cast<size_type>(pos - data_);
        if (idx >= size_) throw std::out_of_range("Vector::erase");
        std::move(data_ + idx + 1, data_ + size_, data_ + idx);
        std::destroy_at(data_ + --size_);
        return data_ + idx;
    }

    void clear() noexcept {
        std::destroy_n(data_, size_);
        size_ = 0;
    }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    friend bool operator==(const Vector& a, const Vector& b) {
        return a.size_ == b.size_ && std::equal(a.begin(), a.end(), b.begin());
    }
    friend bool operator!=(const Vector& a, const Vector& b) { return !(a == b); }

private:
    T*        data_     = nullptr;
    size_type size_     = 0;
    size_type capacity_ = 0;
};

} // namespace ctr
