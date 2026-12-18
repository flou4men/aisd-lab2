// Laboratory work 2: singly linked linear list (variant 13).
// The whole program is kept in one translation unit: the list class, the
// practical task (cycle detection) and the console menu with self-checks.
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace aisd {

// One list cell: a stored value and a link to the following cell.
template <typename T>
struct Node {
    T value;
    Node<T>* next;

    explicit Node(const T& node_value, Node<T>* next_node = nullptr)
        : value(node_value), next(next_node) {}
};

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
    // function defined below.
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

// Copy-and-swap gives a strong guarantee: a failed copy leaves the target as
// it was, and self-assignment is harmless.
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

// Removes every node with the given value and reports how many were removed.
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

// Deletion stops after exactly size_ nodes, so a cyclic tail link cannot turn
// destruction into an endless loop.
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

// ---------------------------------------------------------------------------
// Practical task of variant 13: cycles in a singly linked list.
// ---------------------------------------------------------------------------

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

namespace {

using IntList = aisd::LinkedList<int>;

constexpr std::size_t kInitialCount = 8;
constexpr int kInitialMin = 10;
constexpr int kInitialMax = 99;
constexpr unsigned int kInitialSeed = 2026U;

const char* bool_text(bool value) {
    return value ? "true" : "false";
}

// ---------------------------------------------------------------------------
// Console helpers and menu handlers.
// ---------------------------------------------------------------------------

// Reads an integer and keeps asking while the stream cannot parse one.
int read_int(const char* prompt) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            return value;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "please enter an integer\n";
    }
}

std::size_t read_index(const char* prompt) {
    const int index = read_int(prompt);
    if (index < 0) {
        throw std::out_of_range("the index must not be negative");
    }
    return static_cast<std::size_t>(index);
}

void print_list(const IntList& list) {
    std::cout << "list: " << list << " (size " << list.size() << ")\n";
}

void print_menu() {
    std::cout << "\n--- menu ---\n"
              << " 1 - print the list\n"
              << " 2 - push an element to the head\n"
              << " 3 - push an element to the tail\n"
              << " 4 - push a copy of the list to the head\n"
              << " 5 - push a copy of the list to the tail\n"
              << " 6 - pop the head element\n"
              << " 7 - pop the tail element\n"
              << " 8 - delete every node with a given value\n"
              << " 9 - read an element by index\n"
              << "10 - write an element by index\n"
              << "11 - copy the list (copy constructor) and compare\n"
              << "12 - refill the list with random values\n"
              << "13 - practical task: cycle detection and safe printing\n"
              << "14 - incorrect operations and exceptions\n"
              << "15 - run the built-in self-checks\n"
              << "16 - show this menu again\n"
              << " 0 - exit\n";
}

void handle_push_head(IntList& list) {
    const int value = read_int("value: ");
    list.push_head(value);
    print_list(list);
}

void handle_push_tail(IntList& list) {
    const int value = read_int("value: ");
    list.push_tail(value);
    print_list(list);
}

void handle_prepend_copy(IntList& list) {
    const IntList copy(list);
    list.push_head(copy);
    print_list(list);
}

void handle_append_copy(IntList& list) {
    const IntList copy(list);
    list.push_tail(copy);
    print_list(list);
}

void handle_delete_value(IntList& list) {
    const int value = read_int("value: ");
    const std::size_t removed = list.delete_node(value);
    std::cout << "removed nodes: " << removed << '\n';
    print_list(list);
}

void handle_read_index(const IntList& list) {
    const std::size_t index = read_index("index: ");
    std::cout << "list[" << index << "] = " << list[index] << '\n';
}

void handle_write_index(IntList& list) {
    const std::size_t index = read_index("index: ");
    const int value = read_int("value: ");
    list[index] = value;
    print_list(list);
}

// The copy owns independent nodes, so modifying it leaves the source intact.
void handle_copy(const IntList& list) {
    IntList copy(list);
    std::cout << "original: " << list << '\n';
    std::cout << "copy    : " << copy << '\n';
    if (!copy.empty()) {
        copy[0] = -1;
        std::cout << "after copy[0] = -1\n";
        std::cout << "original: " << list << '\n';
        std::cout << "copy    : " << copy << '\n';
    }
}

void handle_refill(IntList& list) {
    const int count = read_int("count: ");
    if (count < 0) {
        throw std::invalid_argument("the element count must not be negative");
    }
    const int min_value = read_int("min value: ");
    const int max_value = read_int("max value: ");
    const int seed = read_int("seed: ");
    IntList refilled(static_cast<std::size_t>(count), min_value, max_value,
                     static_cast<unsigned int>(seed));
    list = refilled;
    print_list(list);
}

// Shows the practical task: the cycle is found, printed completely and then
// removed, and every intermediate list is destroyed without endless loops.
void handle_cycle(const IntList& source) {
    if (source.empty()) {
        std::cout << "the list is empty, nothing to test\n";
        return;
    }
    std::cout << "source list: " << source << '\n';
    std::cout << "has_cycle(source): " << bool_text(aisd::has_cycle(source))
              << '\n';

    const std::size_t target =
        read_index("cycle target index: ") % source.size();
    IntList cyclic(source);
    aisd::make_cycle(cyclic, target);

    std::cout << "cyclic list: " << cyclic << " (size " << cyclic.size()
              << ")\n";
    std::cout << "has_cycle(cyclic): " << bool_text(aisd::has_cycle(cyclic))
              << '\n';

    const IntList linear_copy(cyclic);
    std::cout << "copy of the cyclic list: " << linear_copy
              << ", has_cycle: " << bool_text(aisd::has_cycle(linear_copy))
              << '\n';

    // Structural changes on a cyclic list are rejected by the class.
    try {
        cyclic.push_tail(0);
    } catch (const std::exception& error) {
        std::cout << "error: " << error.what() << '\n';
    }

    aisd::break_cycle(cyclic);
    std::cout << "after break_cycle: " << cyclic
              << ", has_cycle: " << bool_text(aisd::has_cycle(cyclic)) << '\n';
}

void handle_incorrect_operations(const IntList& list) {
    try {
        std::cout << list[list.size()] << '\n';
    } catch (const std::exception& error) {
        std::cout << "index outside the list -> " << error.what() << '\n';
    }

    try {
        IntList empty_list;
        empty_list.pop_heads();
    } catch (const std::exception& error) {
        std::cout << "pop from an empty list -> " << error.what() << '\n';
    }

    try {
        IntList self_append(list);
        self_append.push_tail(self_append);
    } catch (const std::exception& error) {
        std::cout << "append a list to itself -> " << error.what() << '\n';
    }

    try {
        IntList broken_random(3, 10, 1, kInitialSeed);
        std::cout << broken_random << '\n';
    } catch (const std::exception& error) {
        std::cout << "wrong random range -> " << error.what() << '\n';
    }
}

// ---------------------------------------------------------------------------
// Built-in self-checks: they verify the class and the task without extra files.
// ---------------------------------------------------------------------------

void require(bool condition, const char* text, int& failures) {
    if (!condition) {
        std::cout << "FAILED: " << text << '\n';
        ++failures;
    }
}

template <typename Exception, typename Action>
void require_throws(Action action, const char* text, int& failures) {
    try {
        action();
    } catch (const Exception&) {
        return;
    } catch (const std::exception&) {
        std::cout << "FAILED: " << text << " threw an unexpected exception\n";
        ++failures;
        return;
    }
    std::cout << "FAILED: " << text << " did not throw\n";
    ++failures;
}

// Compares the printed form with the expected text without using containers.
bool printed_equals(const IntList& list, const char* expected) {
    std::ostringstream stream;
    stream << list;
    return stream.str() == expected;
}

void check_list_operations(int& failures) {
    IntList empty_list;
    require(empty_list.empty(), "a default list is empty", failures);
    require(printed_equals(empty_list, "[]"), "a default list prints as []",
            failures);

    IntList list;
    list.push_tail(1);
    list.push_tail(2);
    list.push_head(0);
    require(printed_equals(list, "[0, 1, 2]"), "push keeps the order", failures);
    list.pop_heads();
    require(printed_equals(list, "[1, 2]"), "pop_heads removes the first element",
            failures);
    list.pop_tails();
    require(printed_equals(list, "[1]"), "pop_tails removes the last element",
            failures);

    require_throws<std::logic_error>([&empty_list] { empty_list.pop_heads(); },
                                     "pop_heads on an empty list", failures);

    list[0] = 5;
    require(list[0] == 5, "index access writes an element", failures);
    require_throws<std::out_of_range>([&list] { list[list.size()] = 0; },
                                      "index access outside the list", failures);

    IntList removable;
    for (int value = 1; value <= 5; ++value) {
        removable.push_tail(value);
    }
    removable.push_tail(3);
    const std::size_t removed = removable.delete_node(3);
    require(removed == 2, "delete_node removes every matching node", failures);
    require(printed_equals(removable, "[1, 2, 4, 5]"), "delete_node keeps others",
            failures);
    require(removable.delete_node(99) == 0,
            "delete_node of an absent value removes nothing", failures);
}

void check_copy_and_lists(int& failures) {
    IntList source;
    source.push_tail(1);
    source.push_tail(2);
    source.push_tail(3);

    IntList copy(source);
    require(copy.head() != source.head(), "the copy owns its own nodes", failures);
    copy[0] = 100;
    require(source[0] == 1, "changing the copy does not change the source",
            failures);

    IntList assigned;
    assigned = source;
    require(printed_equals(assigned, "[1, 2, 3]"), "assignment copies the values",
            failures);
    IntList& self = assigned;
    assigned = self;
    require(printed_equals(assigned, "[1, 2, 3]"), "self-assignment keeps the list",
            failures);

    IntList appendix;
    appendix.push_tail(4);
    appendix.push_tail(5);
    assigned.push_tail(appendix);
    require(printed_equals(assigned, "[1, 2, 3, 4, 5]"), "push_tail appends a list",
            failures);
    assigned.push_head(appendix);
    require(printed_equals(assigned, "[4, 5, 1, 2, 3, 4, 5]"),
            "push_head prepends a list in the original order", failures);
    require_throws<std::invalid_argument>(
        [&assigned] { assigned.push_tail(assigned); },
        "push_tail of the list into itself", failures);

    const IntList first(5, 10, 20, 42U);
    const IntList second(5, 10, 20, 42U);
    std::ostringstream first_stream;
    std::ostringstream second_stream;
    first_stream << first;
    second_stream << second;
    require(first_stream.str() == second_stream.str(),
            "the same seed gives the same sequence", failures);
    require_throws<std::invalid_argument>(
        [] { const IntList broken(3, 10, 1, 1U); (void)broken; },
        "random filling with a wrong range", failures);
}

void check_cycles(int& failures) {
    IntList linear;
    for (int value = 1; value <= 4; ++value) {
        linear.push_tail(value);
    }
    require(!aisd::has_cycle(linear), "a linear list has no cycle", failures);

    {
        IntList cyclic(linear);
        aisd::make_cycle(cyclic, 1);
        require(aisd::has_cycle(cyclic), "a linked tail is reported as a cycle",
                failures);
        require(printed_equals(cyclic, "[1, 2, 3, 4]"),
                "a cyclic list prints every element once", failures);
        require(cyclic.size() == 4, "a cyclic list keeps its element count",
                failures);
        require_throws<std::logic_error>([&cyclic] { cyclic.push_tail(0); },
                                         "mutation of a cyclic list", failures);

        const IntList copy(cyclic);
        require(!aisd::has_cycle(copy), "a copy of a cyclic list is linear",
                failures);

        aisd::break_cycle(cyclic);
        require(!aisd::has_cycle(cyclic), "break_cycle restores the linear list",
                failures);
    }

    {
        IntList single;
        single.push_tail(7);
        aisd::make_cycle(single, 0);
        require(aisd::has_cycle(single), "a one-node cycle is detected", failures);
    }

    IntList empty_list;
    require_throws<std::logic_error>(
        [&empty_list] { aisd::make_cycle(empty_list, 0); },
        "make_cycle on an empty list", failures);
    require_throws<std::out_of_range>(
        [&linear] { aisd::make_cycle(linear, 4); },
        "make_cycle with an index outside the list", failures);
}

void handle_self_checks() {
    int failures = 0;
    check_list_operations(failures);
    check_copy_and_lists(failures);
    check_cycles(failures);
    if (failures == 0) {
        std::cout << "All checks passed.\n";
    } else {
        std::cout << "Failed checks: " << failures << '\n';
    }
}

}  // namespace

int main() {
    std::cout << "Laboratory work 2: singly linked linear list, variant 13\n";

    IntList list(kInitialCount, kInitialMin, kInitialMax, kInitialSeed);
    std::cout << "initial list: " << list << '\n';
    print_menu();

    bool running = true;
    while (running) {
        const int choice = read_int("choice: ");
        try {
            switch (choice) {
                case 0:
                    running = false;
                    break;
                case 1:
                    print_list(list);
                    break;
                case 2:
                    handle_push_head(list);
                    break;
                case 3:
                    handle_push_tail(list);
                    break;
                case 4:
                    handle_prepend_copy(list);
                    break;
                case 5:
                    handle_append_copy(list);
                    break;
                case 6:
                    list.pop_heads();
                    print_list(list);
                    break;
                case 7:
                    list.pop_tails();
                    print_list(list);
                    break;
                case 8:
                    handle_delete_value(list);
                    break;
                case 9:
                    handle_read_index(list);
                    break;
                case 10:
                    handle_write_index(list);
                    break;
                case 11:
                    handle_copy(list);
                    break;
                case 12:
                    handle_refill(list);
                    break;
                case 13:
                    handle_cycle(list);
                    break;
                case 14:
                    handle_incorrect_operations(list);
                    break;
                case 15:
                    handle_self_checks();
                    break;
                case 16:
                    print_menu();
                    break;
                default:
                    std::cout << "unknown menu item\n";
                    break;
            }
        } catch (const std::exception& error) {
            std::cout << "error: " << error.what() << '\n';
        }
    }

    std::cout << "bye\n";
    return 0;
}
