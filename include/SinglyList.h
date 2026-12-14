#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <algorithm>

template<typename T, typename Alloc = std::allocator<T>>
class SinglyList {
public:
    struct Node {
        T data;
        Node* next;

        Node(const T& val, Node* nxt) : data(val), next(nxt) {}
    };

    using NodeAlloc = typename std::allocator_traits<Alloc>::template rebind_alloc<Node>;
    using NodeAllocTraits = std::allocator_traits<NodeAlloc>;

    SinglyList() : head_(nullptr), size_(0), alloc_() {}

    SinglyList(const SinglyList& other)
        : head_(nullptr), size_(0), alloc_(other.alloc_) {
        Node* tail = nullptr;
        for (Node* cur = other.head_; cur != nullptr; cur = cur->next) {
            Node* node = create_node(cur->data, nullptr);
            if (!head_) head_ = node;
            else         tail->next = node;
            tail = node;
            ++size_;
        }
    }

    SinglyList(SinglyList&& other) noexcept
        : head_(other.head_), size_(other.size_), alloc_(std::move(other.alloc_)) {
        other.head_ = nullptr;
        other.size_ = 0;
    }

    ~SinglyList() { clear(); }

    SinglyList& operator=(const SinglyList& other) {
        if (this == &other) return *this;
        SinglyList tmp(other);
        swap(tmp);
        return *this;
    }

    SinglyList& operator=(SinglyList&& other) noexcept {
        if (this == &other) return *this;
        clear();
        head_ = other.head_;
        size_ = other.size_;
        alloc_ = std::move(other.alloc_);
        other.head_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    void push_back(const T& value) {
        Node* node = create_node(value, nullptr);
        if (!head_) {
            head_ = node;
        } else {
            Node* cur = head_;
            while (cur->next) cur = cur->next;
            cur->next = node;
        }
        ++size_;
    }

    void insert(size_t pos, const T& value) {
        if (pos > size_) throw std::out_of_range("SinglyList::insert");

        if (pos == 0) {
            Node* node = create_node(value, head_);
            head_ = node;
            ++size_;
            return;
        }
        Node* prev = head_;
        for (size_t i = 0; i < pos - 1; ++i) prev = prev->next;

        Node* node = create_node(value, prev->next);
        prev->next = node;
        ++size_;
    }

    void erase(size_t pos) {
        if (pos >= size_) throw std::out_of_range("SinglyList::erase");

        if (pos == 0) {
            Node* old = head_;
            head_ = head_->next;
            destroy_node(old);
            --size_;
            return;
        }
        Node* prev = head_;
        for (size_t i = 0; i < pos - 1; ++i) prev = prev->next;
        Node* old = prev->next;
        prev->next = old->next;
        destroy_node(old);
        --size_;
    }

    size_t size() const { return size_; }

    bool empty() const { return size_ == 0; }

    T& operator[](size_t i) { return node_at(i)->data; }
    const T& operator[](size_t i) const { return node_at(i)->data; }

    T& at(size_t i) {
        if (i >= size_) throw std::out_of_range("SinglyList::at");
        return node_at(i)->data;
    }

    struct iterator {
        Node* ptr;
        T& operator*() const { return ptr->data; }
        T* operator->() const { return &ptr->data; }
        T& get() const { return ptr->data; }
        iterator& operator++() { ptr = ptr->next; return *this; }
        iterator operator++(int) { iterator t = *this; ++ptr; return t; }
        bool operator==(const iterator& o) const { return ptr == o.ptr; }
        bool operator!=(const iterator& o) const { return ptr != o.ptr; }
    };

    struct const_iterator {
        const Node* ptr;
        const T& operator*() const { return ptr->data; }
        const T* operator->() const { return &ptr->data; }
        const T& get() const { return ptr->data; }
        const_iterator& operator++() { ptr = ptr->next; return *this; }
        const_iterator operator++(int) { const_iterator t = *this; ++ptr; return t; }
        bool operator==(const const_iterator& o) const { return ptr == o.ptr; }
        bool operator!=(const const_iterator& o) const { return ptr != o.ptr; }
    };

    iterator begin() { return iterator{head_}; }
    iterator end()   { return iterator{nullptr}; }
    const_iterator begin() const { return const_iterator{head_}; }
    const_iterator end()   const { return const_iterator{nullptr}; }

private:
    Node* head_;
    size_t size_;
    NodeAlloc alloc_;

    Node* create_node(const T& value, Node* next) {
        Node* p = NodeAllocTraits::allocate(alloc_, 1);
        NodeAllocTraits::construct(alloc_, p, value, next);
        return p;
    }

    void destroy_node(Node* p) {
        NodeAllocTraits::destroy(alloc_, p);
        NodeAllocTraits::deallocate(alloc_, p, 1);
    }

    Node* node_at(size_t pos) const {
        if (pos >= size_) throw std::out_of_range("SinglyList::node_at");
        Node* cur = head_;
        for (size_t i = 0; i < pos; ++i) cur = cur->next;
        return cur;
    }

    void clear() {
        while (head_) {
            Node* next = head_->next;
            destroy_node(head_);
            head_ = next;
        }
        size_ = 0;
    }

    void swap(SinglyList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(size_, other.size_);
        std::swap(alloc_, other.alloc_);
    }
};