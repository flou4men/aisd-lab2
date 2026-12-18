// Singly linked linear list: storage, insertion, removal and printing.
#ifndef AISD_LAB2_LINKED_LIST_HPP_
#define AISD_LAB2_LINKED_LIST_HPP_

#include <cstddef>
#include <ostream>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "node.hpp"

namespace aisd {

// Singly linked linear list. The class owns every node it stores and keeps
// the head, the tail and the number of elements.
template <typename T>
class LinkedList {
public:
    LinkedList() noexcept = default;
    LinkedList(const LinkedList& other);
    LinkedList(std::size_t count, T min_value, T max_value, unsigned int seed);
    LinkedList& operator=(const LinkedList& other);
    ~LinkedList();

    void push_tail(const T& value);
    void push_tail(const LinkedList& other);
    void push_head(const T& value);
    void push_head(const LinkedList& other);

    void pop_heads();
    void pop_tails();
    std::size_t delete_node(const T& value);

    // Index access throws std::out_of_range for a linear list when the index
    // is outside [0, size()).
    T& operator[](std::size_t index);
    const T& operator[](std::size_t index) const;

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    const Node<T>* head() const noexcept { return head_; }

    void clear() noexcept;
    void swap(LinkedList& other) noexcept;

private:
    Node<T>* node_at(std::size_t index) const;
    void check_index(std::size_t index) const;
    void ensure_linear() const;

    // A cycle can only be created through make_cycle(), which is a free
    // function from list_tasks.hpp.
    template <typename U>
    friend void make_cycle(LinkedList<U>& list, std::size_t index);
    template <typename U>
    friend void break_cycle(LinkedList<U>& list) noexcept;

    Node<T>* head_ = nullptr;
    Node<T>* tail_ = nullptr;
    std::size_t size_ = 0;
    bool cycled_ = false;
};

// Printing is bounded by the stored element count, so the operator never
// walks a cyclic link by accident.
template <typename T>
std::ostream& operator<<(std::ostream& stream, const LinkedList<T>& list) {
    stream << '[';
    const Node<T>* current = list.head();
    for (std::size_t index = 0; index < list.size(); ++index) {
        if (index != 0) {
            stream << ", ";
        }
        stream << current->value;
        current = current->next;
    }
    return stream << ']';
}

template <typename T>
LinkedList<T>::LinkedList(std::size_t count, T min_value, T max_value,
                          unsigned int seed) {
    if (count > 0 && max_value < min_value) {
        throw std::invalid_argument(
            "LinkedList: min_value must not exceed max_value");
    }
    std::mt19937 engine(seed);
    if constexpr (std::is_integral_v<T>) {
        std::uniform_int_distribution<long long> distribution(
            static_cast<long long>(min_value), static_cast<long long>(max_value));
        for (std::size_t index = 0; index < count; ++index) {
            push_tail(static_cast<T>(distribution(engine)));
        }
    } else if constexpr (std::is_floating_point_v<T>) {
        std::uniform_real_distribution<double> distribution(
            static_cast<double>(min_value), static_cast<double>(max_value));
        for (std::size_t index = 0; index < count; ++index) {
            push_tail(static_cast<T>(distribution(engine)));
        }
    } else {
        static_assert(std::is_arithmetic_v<T>,
                      "random filling requires an arithmetic value type");
    }
}

template <typename T>
LinkedList<T>::LinkedList(const LinkedList& other) {
    const Node<T>* current = other.head_;
    for (std::size_t index = 0; index < other.size_; ++index) {
        push_tail(current->value);
        current = current->next;
    }
}

template <typename T>
LinkedList<T>& LinkedList<T>::operator=(const LinkedList& other) {
    if (this != &other) {
        LinkedList<T> copy(other);
        swap(copy);
    }
    return *this;
}

template <typename T>
LinkedList<T>::~LinkedList() {
    clear();
}

template <typename T>
void LinkedList<T>::push_tail(const T& value) {
    ensure_linear();
    Node<T>* node = new Node<T>(value);
    if (tail_ != nullptr) {
        tail_->next = node;
    } else {
        head_ = node;
    }
    tail_ = node;
    ++size_;
}

// Appending a list copies its values, so the source list is never shared.
template <typename T>
void LinkedList<T>::push_tail(const LinkedList& other) {
    if (&other == this) {
        throw std::invalid_argument("push_tail: cannot append a list to itself");
    }
    ensure_linear();
    const Node<T>* current = other.head_;
    for (std::size_t index = 0; index < other.size_; ++index) {
        push_tail(current->value);
        current = current->next;
    }
}

template <typename T>
void LinkedList<T>::push_head(const T& value) {
    ensure_linear();
    Node<T>* node = new Node<T>(value, head_);
    head_ = node;
    if (tail_ == nullptr) {
        tail_ = node;
    }
    ++size_;
}

// Prepending walks the source list backwards to keep its original order.
template <typename T>
void LinkedList<T>::push_head(const LinkedList& other) {
    if (&other == this) {
        throw std::invalid_argument("push_head: cannot prepend a list to itself");
    }
    ensure_linear();
    for (std::size_t index = other.size_; index > 0; --index) {
        push_head(other.node_at(index - 1)->value);
    }
}

template <typename T>
void LinkedList<T>::pop_heads() {
    ensure_linear();
    if (head_ == nullptr) {
        throw std::logic_error("pop_heads: the list is empty");
    }
    Node<T>* old_head = head_;
    head_ = head_->next;
    delete old_head;
    --size_;
    if (head_ == nullptr) {
        tail_ = nullptr;
    }
}

template <typename T>
void LinkedList<T>::pop_tails() {
    ensure_linear();
    if (head_ == nullptr) {
        throw std::logic_error("pop_tails: the list is empty");
    }
    if (head_ == tail_) {
        delete head_;
        head_ = nullptr;
        tail_ = nullptr;
        --size_;
        return;
    }
    Node<T>* new_tail = node_at(size_ - 2);
    delete new_tail->next;
    new_tail->next = nullptr;
    tail_ = new_tail;
    --size_;
}

template <typename T>
std::size_t LinkedList<T>::delete_node(const T& value) {
    ensure_linear();
    std::size_t removed = 0;
    while (head_ != nullptr && head_->value == value) {
        Node<T>* old_head = head_;
        head_ = head_->next;
        delete old_head;
        --size_;
        ++removed;
    }
    if (head_ == nullptr) {
        tail_ = nullptr;
        return removed;
    }
    Node<T>* current = head_;
    while (current->next != nullptr) {
        if (current->next->value == value) {
            Node<T>* removed_node = current->next;
            current->next = removed_node->next;
            if (removed_node == tail_) {
                tail_ = current;
            }
            delete removed_node;
            --size_;
            ++removed;
        } else {
            current = current->next;
        }
    }
    return removed;
}

template <typename T>
T& LinkedList<T>::operator[](std::size_t index) {
    check_index(index);
    return node_at(index)->value;
}

template <typename T>
const T& LinkedList<T>::operator[](std::size_t index) const {
    check_index(index);
    return node_at(index)->value;
}

template <typename T>
void LinkedList<T>::check_index(std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("LinkedList: index is out of range");
    }
}

// Structural changes are only defined for a linear list.
template <typename T>
void LinkedList<T>::ensure_linear() const {
    if (cycled_) {
        throw std::logic_error(
            "LinkedList: the list is cyclic, mutation is not allowed");
    }
}

template <typename T>
Node<T>* LinkedList<T>::node_at(std::size_t index) const {
    Node<T>* current = head_;
    for (std::size_t step = 0; step < index; ++step) {
        current = current->next;
    }
    return current;
}

// Deletion stops after exactly size_ nodes, so a cyclic tail link cannot
// turn destruction into an endless loop.
template <typename T>
void LinkedList<T>::clear() noexcept {
    Node<T>* current = head_;
    for (std::size_t index = 0; index < size_ && current != nullptr; ++index) {
        Node<T>* following = nullptr;
        if (index + 1 < size_) {
            following = current->next;
        }
        delete current;
        current = following;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
    cycled_ = false;
}

template <typename T>
void LinkedList<T>::swap(LinkedList& other) noexcept {
    std::swap(head_, other.head_);
    std::swap(tail_, other.tail_);
    std::swap(size_, other.size_);
    std::swap(cycled_, other.cycled_);
}

}  // namespace aisd

#endif  // AISD_LAB2_LINKED_LIST_HPP_
