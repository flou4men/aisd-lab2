// Practical task for variant 13: cycles in a singly linked list.
#ifndef AISD_LAB2_LIST_TASKS_HPP_
#define AISD_LAB2_LIST_TASKS_HPP_

#include <cstddef>
#include <stdexcept>

#include "linked_list.hpp"

namespace aisd {

// Floyd's "tortoise and hare" algorithm. The fast pointer either reaches the
// end of the list (no cycle) or meets the slow pointer (cycle).
template <typename T>
bool has_cycle(const LinkedList<T>& list) {
    const Node<T>* slow = list.head();
    const Node<T>* fast = list.head();
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) {
            return true;
        }
    }
    return false;
}

// Links the last node to the node with the given index. The element counter is
// not changed, so printing and destruction still visit every node exactly once.
template <typename T>
void make_cycle(LinkedList<T>& list, std::size_t index) {
    if (list.empty()) {
        throw std::logic_error("make_cycle: the list is empty");
    }
    if (index >= list.size()) {
        throw std::out_of_range("make_cycle: index is out of range");
    }
    if (list.cycled_) {
        return;
    }
    list.tail_->next = list.node_at(index);
    list.cycled_ = true;
}

// Restores the linear form of the list.
template <typename T>
void break_cycle(LinkedList<T>& list) noexcept {
    if (list.cycled_) {
        list.tail_->next = nullptr;
        list.cycled_ = false;
    }
}

}  // namespace aisd

#endif  // AISD_LAB2_LIST_TASKS_HPP_
