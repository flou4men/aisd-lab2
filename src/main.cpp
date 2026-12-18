// Laboratory work 2: singly linked linear list (variant 13).
#include <cstddef>
#include <exception>
#include <iostream>

#include "linked_list.hpp"

namespace {

void print_list(const aisd::LinkedList<int>& list) {
    std::cout << "list: " << list << " (size " << list.size() << ")\n";
}

void report_error(const std::exception& error) {
    std::cout << "caught exception: " << error.what() << '\n';
}

}  // namespace

int main() {
    aisd::LinkedList<int> numbers;
    for (int value = 1; value <= 5; ++value) {
        numbers.push_tail(value * 10);
    }
    print_list(numbers);

    numbers.push_head(5);
    print_list(numbers);

    aisd::LinkedList<int> random_values(6, 10, 99, 2026U);
    print_list(random_values);

    numbers.pop_heads();
    numbers.pop_tails();
    print_list(numbers);

    aisd::LinkedList<int> prefix;
    prefix.push_tail(100);
    prefix.push_tail(200);
    numbers.push_head(prefix);
    numbers.push_tail(prefix);
    print_list(numbers);

    // A copy owns its own nodes, so changing it does not touch the source.
    aisd::LinkedList<int> copy(numbers);
    copy[0] = -1;
    copy[2] = -2;
    print_list(numbers);
    print_list(copy);
    std::cout << "copy[1] = " << copy[1] << '\n';

    aisd::LinkedList<int> assigned;
    assigned.push_tail(7);
    assigned = numbers;
    print_list(assigned);

    const std::size_t removed = numbers.delete_node(100);
    std::cout << "removed nodes with value 100: " << removed << '\n';
    print_list(numbers);

    try {
        copy[copy.size()] = 0;
    } catch (const std::exception& error) {
        report_error(error);
    }

    try {
        aisd::LinkedList<int> empty_list;
        empty_list.pop_tails();
    } catch (const std::exception& error) {
        report_error(error);
    }

    try {
        numbers.push_tail(numbers);
    } catch (const std::exception& error) {
        report_error(error);
    }

    try {
        aisd::LinkedList<int> broken_random(4, 10, 1, 7U);
        print_list(broken_random);
    } catch (const std::exception& error) {
        report_error(error);
    }
    return 0;
}
