#ifndef CUSTOM_FORWARD_LIST_HPP
#define CUSTOM_FORWARD_LIST_HPP

#include <cstddef>
#include <iterator>
#include <memory_resource>
#include <stdexcept>
#include <type_traits>

#include "../include/memory_resource.hpp"

template <typename T>
struct ListNode {
    T data;
    ListNode* next;

    ListNode(const T& value) : data(value), next(nullptr) {}
    ListNode(T&& value) : data(std::move(value)), next(nullptr) {}

    ListNode() : next(nullptr) {}
};

template <typename T>
class ForwardListIterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using reference = T&;

   private:
    ListNode<T>* current_;

   public:
    explicit ForwardListIterator(ListNode<T>* node = nullptr)
        : current_(node) {}

    template <typename U>
    ForwardListIterator(
        const ForwardListIterator<U>& other,
        typename std::enable_if<std::is_same_v<T, const U>>::type* = nullptr)
        : current_(reinterpret_cast<ListNode<T>*>(other.get_node())) {}

    reference operator*() const { return current_->data; }

    pointer operator->() const { return &(current_->data); }

    ForwardListIterator& operator++() {
        if (current_) {
            current_ = current_->next;
        }
        return *this;
    }

    ForwardListIterator operator++(int) {
        ForwardListIterator tmp = *this;
        ++(*this);
        return tmp;
    }

    bool operator==(const ForwardListIterator& other) const {
        return current_ == other.current_;
    }

    bool operator!=(const ForwardListIterator& other) const {
        return !(*this == other);
    }

    ListNode<T>* get_node() const { return current_; }

    operator ForwardListIterator<const T>() const {
        return ForwardListIterator<const T>(current_);
    }

    template <typename U>
    friend class ForwardListIterator;
};

template <typename T>
class CustomForwardList {
   public:
    using value_type = T;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;
    using iterator = ForwardListIterator<T>;
    using const_iterator = ForwardListIterator<const T>;
    using size_type = std::size_t;

   private:
    ListNode<T>* head_;
    std::pmr::polymorphic_allocator<ListNode<T>> allocator_;

   public:
    explicit CustomForwardList(FixedBlockMemoryResource* mr = nullptr)
        : head_(nullptr),
          allocator_(mr ? static_cast<std::pmr::memory_resource*>(mr)
                        : std::pmr::get_default_resource()) {}

    ~CustomForwardList() { clear(); }

    CustomForwardList(const CustomForwardList& other)
        : head_(nullptr), allocator_(other.allocator_) {
        if (other.head_) {
            head_ = copy_list(other.head_);
        }
    }

    CustomForwardList& operator=(const CustomForwardList& other) {
        if (this != &other) {
            clear();

            if (other.head_) {
                head_ = copy_list(other.head_);
            }
        }
        return *this;
    }

    CustomForwardList(CustomForwardList&& other) noexcept
        : head_(other.head_), allocator_(other.allocator_) {
        other.head_ = nullptr;
    }

    CustomForwardList& operator=(CustomForwardList&& other) noexcept {
        if (this != &other) {
            clear();

            head_ = other.head_;
            allocator_ = other.allocator_;

            other.head_ = nullptr;
        }
        return *this;
    }

    void push_front(const T& value) {
        ListNode<T>* new_node = allocator_.allocate(1);
        try {
            std::construct_at(&new_node->data, value);
        } catch (...) {
            allocator_.deallocate(new_node, 1);
            throw;
        }

        new_node->next = head_;
        head_ = new_node;
    }

    void push_front(T&& value) {
        ListNode<T>* new_node = allocator_.allocate(1);
        try {
            std::construct_at(&new_node->data, std::move(value));
        } catch (...) {
            allocator_.deallocate(new_node, 1);
            throw;
        }

        new_node->next = head_;
        head_ = new_node;
    }

    void pop_front() {
        if (head_) {
            ListNode<T>* old_head = head_;
            head_ = head_->next;

            std::destroy_at(&old_head->data);
            allocator_.deallocate(old_head, 1);
        }
    }

    void clear() {
        while (head_) {
            ListNode<T>* temp = head_;
            head_ = head_->next;

            std::destroy_at(&temp->data);
            allocator_.deallocate(temp, 1);
        }
    }
    bool empty() const { return head_ == nullptr; }

    iterator begin() { return iterator(head_); }

    const_iterator begin() const { return const_iterator(head_); }

    iterator end() { return iterator(nullptr); }

    const_iterator end() const { return const_iterator(nullptr); }

    reference front() {
        if (empty()) {
            throw std::runtime_error("List is empty");
        }
        return head_->data;
    }

    const_reference front() const {
        if (empty()) {
            throw std::runtime_error("List is empty");
        }
        return head_->data;
    }

    iterator insert_after(const_iterator pos, const T& value) {
        ListNode<const T>* const_pos_node = pos.get_node();
        if (!const_pos_node) {
            throw std::invalid_argument("Invalid position for insert_after");
        }
        ListNode<T>* pos_node = reinterpret_cast<ListNode<T>*>(const_pos_node);
        ListNode<T>* new_node = allocator_.allocate(1);
        try {
            std::construct_at(&new_node->data, value);
        } catch (...) {
            allocator_.deallocate(new_node, 1);
            throw;
        }

        new_node->next = pos_node->next;
        pos_node->next = new_node;

        return iterator(new_node);
    }

    iterator insert_after(iterator pos, const T& value) {
        const_iterator cpos = static_cast<const_iterator>(pos);
        return insert_after(cpos, value);
    }

    iterator insert_after(const_iterator pos, T&& value) {
        ListNode<const T>* const_pos_node = pos.get_node();
        if (!const_pos_node) {
            throw std::invalid_argument("Invalid position for insert_after");
        }
        ListNode<T>* pos_node = reinterpret_cast<ListNode<T>*>(const_pos_node);
        ListNode<T>* new_node = allocator_.allocate(1);
        try {
            std::construct_at(&new_node->data, std::move(value));
        } catch (...) {
            allocator_.deallocate(new_node, 1);
            throw;
        }

        new_node->next = pos_node->next;
        pos_node->next = new_node;

        return iterator(new_node);
    }

    iterator insert_after(iterator pos, T&& value) {
        const_iterator cpos = static_cast<const_iterator>(pos);
        return insert_after(cpos, std::move(value));
    }

    iterator erase_after(const_iterator pos) {
        ListNode<const T>* const_pos_node = pos.get_node();
        if (!const_pos_node || !const_pos_node->next) {
            throw std::invalid_argument("Invalid position for erase_after");
        }

        ListNode<T>* pos_node = reinterpret_cast<ListNode<T>*>(const_pos_node);
        ListNode<T>* node_to_erase = pos_node->next;
        pos_node->next = node_to_erase->next;
        std::destroy_at(&node_to_erase->data);
        allocator_.deallocate(node_to_erase, 1);
        return iterator(pos_node->next);
    }

   private:
    ListNode<T>* copy_list(ListNode<T>* source_head) {
        if (!source_head) return nullptr;
        ListNode<T>* new_head = allocator_.allocate(1);
        try {
            std::construct_at(&new_head->data, source_head->data);
        } catch (...) {
            allocator_.deallocate(new_head, 1);
            throw;
        }

        ListNode<T>* current_new = new_head;
        ListNode<T>* current_source = source_head->next;

        while (current_source) {
            ListNode<T>* new_node = allocator_.allocate(1);
            try {
                std::construct_at(&new_node->data, current_source->data);
            } catch (...) {
                destroy_list(new_head);
                allocator_.deallocate(new_node, 1);
                throw;
            }

            current_new->next = new_node;
            current_new = new_node;
            current_source = current_source->next;
        }

        return new_head;
    }

    void destroy_list(ListNode<T>* head) {
        while (head) {
            ListNode<T>* temp = head;
            head = head->next;

            std::destroy_at(&temp->data);
            allocator_.deallocate(temp, 1);
        }
    }
};

#endif  // CUSTOM_FORWARD_LIST_HPP