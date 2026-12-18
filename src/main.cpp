// Laboratory work 2: singly linked linear list (variant 13).
// Practical task: cycle detection with correct printing of a cyclic list.
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "linked_list.hpp"
#include "list_tasks.hpp"

namespace {

using IntList = aisd::LinkedList<int>;

constexpr std::size_t kInitialCount = 8;
constexpr int kInitialMin = 10;
constexpr int kInitialMax = 99;
constexpr unsigned int kInitialSeed = 2026U;

const char* bool_text(bool value) {
    return value ? "true" : "false";
}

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
              << "15 - show this menu again\n"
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

    const std::size_t target = read_index("cycle target index: ") % source.size();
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
