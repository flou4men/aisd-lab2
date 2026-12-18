// Node of the singly linked list.
#ifndef AISD_LAB2_NODE_HPP_
#define AISD_LAB2_NODE_HPP_

#include <cstddef>

namespace aisd {

// One list cell: a stored value and a link to the following cell.
template <typename T>
struct Node {
    T value;
    Node<T>* next;

    explicit Node(const T& node_value, Node<T>* next_node = nullptr)
        : value(node_value), next(next_node) {}
};

}  // namespace aisd

#endif  // AISD_LAB2_NODE_HPP_
