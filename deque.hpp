#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include "exceptions.hpp"
#include <cstddef>

namespace sjtu {

template<class T>
class deque {
    T **slots_ = nullptr;
    size_t capacity_ = 0, head_ = 0, size_ = 0;

    T *&slot(size_t index) { return slots_[(head_ + index) & (capacity_ - 1)]; }
    T *slot(size_t index) const { return slots_[(head_ + index) & (capacity_ - 1)]; }

    void reserve_one() {
        if (size_ < capacity_) return;
        const size_t next = capacity_ ? capacity_ * 2 : 8;
        T **replacement = new T *[next];
        for (size_t i = 0; i < size_; ++i) replacement[i] = slot(i);
        delete[] slots_;
        slots_ = replacement;
        capacity_ = next;
        head_ = 0;
    }

    void swap_storage(deque &other) noexcept {
        T **p = slots_; slots_ = other.slots_; other.slots_ = p;
        size_t n = capacity_; capacity_ = other.capacity_; other.capacity_ = n;
        n = head_; head_ = other.head_; other.head_ = n;
        n = size_; size_ = other.size_; other.size_ = n;
    }

    template<bool Const, class Mutable, class Immutable> struct select { typedef Mutable type; };
    template<class Mutable, class Immutable> struct select<true, Mutable, Immutable> { typedef Immutable type; };

public:
    template<bool Const>
    class basic_iterator {
        friend class deque;
        template<bool> friend class basic_iterator;
        typedef typename select<Const, deque *, const deque *>::type owner_type;
        owner_type owner_ = nullptr;
        std::ptrdiff_t index_ = 0;
        basic_iterator(owner_type owner, std::ptrdiff_t index) : owner_(owner), index_(index) {}
    public:
        typedef typename select<Const, T &, const T &>::type reference;
        typedef typename select<Const, T *, const T *>::type pointer;
        basic_iterator() = default;
        basic_iterator(const basic_iterator &) = default;
        basic_iterator &operator=(const basic_iterator &) = default;
        // Permit conversion from mutable to const iterators only.
        template<bool Other, typename select<Const || !Other, void, int>::type = 0>
        basic_iterator(const basic_iterator<Other> &other)
            : owner_(other.owner_), index_(other.index_) {}
        basic_iterator operator+(const int &n) const { auto r = *this; r.index_ += n; return r; }
        basic_iterator operator-(const int &n) const { auto r = *this; r.index_ -= n; return r; }
        basic_iterator &operator+=(const int &n) { index_ += n; return *this; }
        basic_iterator &operator-=(const int &n) { index_ -= n; return *this; }
        template<bool Other> int operator-(const basic_iterator<Other> &rhs) const {
            if (owner_ != rhs.owner_) throw invalid_iterator();
            return static_cast<int>(index_ - rhs.index_);
        }
        basic_iterator &operator++() { ++index_; return *this; }
        basic_iterator operator++(int) { auto old = *this; ++*this; return old; }
        basic_iterator &operator--() { --index_; return *this; }
        basic_iterator operator--(int) { auto old = *this; --*this; return old; }
        reference operator*() const {
            if (!owner_ || index_ < 0 || static_cast<size_t>(index_) >= owner_->size_)
                throw invalid_iterator();
            return *owner_->slot(static_cast<size_t>(index_));
        }
        pointer operator->() const noexcept { return owner_->slot(static_cast<size_t>(index_)); }
        template<bool Other> bool operator==(const basic_iterator<Other> &rhs) const {
            return owner_ == rhs.owner_ && index_ == rhs.index_;
        }
        template<bool Other> bool operator!=(const basic_iterator<Other> &rhs) const { return !(*this == rhs); }
    };
    typedef basic_iterator<false> iterator;
    typedef basic_iterator<true> const_iterator;

    deque() = default;
    deque(const deque &other) {
        try {
            for (size_t i = 0; i < other.size_; ++i) push_back(*other.slot(i));
        } catch (...) {
            clear();
            throw;
        }
    }
    ~deque() { clear(); }
    deque &operator=(const deque &other) {
        if (this != &other) { deque copy(other); swap_storage(copy); }
        return *this;
    }
    T &at(const size_t &pos) {
        if (pos >= size_) throw index_out_of_bound();
        return *slot(pos);
    }
    const T &at(const size_t &pos) const {
        if (pos >= size_) throw index_out_of_bound();
        return *slot(pos);
    }
    T &operator[](const size_t &pos) { return at(pos); }
    const T &operator[](const size_t &pos) const { return at(pos); }
    const T &front() const { if (empty()) throw container_is_empty(); return *slot(0); }
    const T &back() const { if (empty()) throw container_is_empty(); return *slot(size_ - 1); }
    iterator begin() { return iterator(this, 0); }
    iterator end() { return iterator(this, size_); }
    const_iterator begin() const { return cbegin(); }
    const_iterator end() const { return cend(); }
    const_iterator cbegin() const { return const_iterator(this, 0); }
    const_iterator cend() const { return const_iterator(this, size_); }
    bool empty() const { return size_ == 0; }
    size_t size() const { return size_; }
    void clear() {
        for (size_t i = 0; i < size_; ++i) delete slot(i);
        delete[] slots_;
        slots_ = nullptr;
        capacity_ = head_ = size_ = 0;
    }
    iterator insert(iterator pos, const T &value) {
        if (pos.owner_ != this || pos.index_ < 0 || static_cast<size_t>(pos.index_) > size_)
            throw invalid_iterator();
        const size_t index = static_cast<size_t>(pos.index_);
        // Copy first: value may alias an existing element, and copying may throw.
        T *element = new T(value);
        try { reserve_one(); } catch (...) { delete element; throw; }
        if (index < size_ / 2) {
            head_ = (head_ - 1) & (capacity_ - 1);
            for (size_t i = 0; i < index; ++i) slot(i) = slot(i + 1);
        } else {
            for (size_t i = size_; i > index; --i) slot(i) = slot(i - 1);
        }
        slot(index) = element;
        ++size_;
        return iterator(this, index);
    }
    iterator erase(iterator pos) {
        if (empty()) throw container_is_empty();
        if (pos.owner_ != this || pos.index_ < 0 || static_cast<size_t>(pos.index_) >= size_)
            throw invalid_iterator();
        const size_t index = static_cast<size_t>(pos.index_);
        delete slot(index);
        if (index < size_ / 2) {
            for (size_t i = index; i > 0; --i) slot(i) = slot(i - 1);
            head_ = (head_ + 1) & (capacity_ - 1);
        } else {
            for (size_t i = index; i + 1 < size_; ++i) slot(i) = slot(i + 1);
        }
        --size_;
        return iterator(this, index);
    }
    void push_back(const T &value) { insert(end(), value); }
    void push_front(const T &value) { insert(begin(), value); }
    void pop_back() { if (empty()) throw container_is_empty(); erase(end() - 1); }
    void pop_front() { if (empty()) throw container_is_empty(); erase(begin()); }
};
}
#endif
