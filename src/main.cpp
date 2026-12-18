// Laboratory work 2: singly linked linear list (variant 13).
#include <iostream>

#include "linked_list.hpp"

namespace {

void print_list(const aisd::LinkedList<int>& list) {
    std::cout << "list: " << list << " (size " << list.size() << ")\n";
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
    return 0;
}
