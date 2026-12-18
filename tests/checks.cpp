// Self-checks for the LinkedList class and for the cycle detection task.
#include <cstddef>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "linked_list.hpp"
#include "list_tasks.hpp"

namespace {

using IntList = aisd::LinkedList<int>;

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

void check_empty_list(int& failures) {
    IntList list;
    require(list.empty(), "a default list is empty", failures);
    require(list.size() == 0, "a default list has size 0", failures);
    require(list.head() == nullptr, "a default list has no head", failures);
    require(printed_equals(list, "[]"), "a default list prints as []", failures);

    list.push_tail(1);
    list.pop_heads();
    require(list.empty(), "popping the only element empties the list", failures);
}

void check_push_and_pop(int& failures) {
    IntList list;
    list.push_tail(1);
    list.push_tail(2);
    list.push_head(0);
    require(printed_equals(list, "[0, 1, 2]"), "push keeps the order", failures);
    require(list.size() == 3, "size grows with every push", failures);

    list.pop_heads();
    require(printed_equals(list, "[1, 2]"), "pop_heads removes the first element",
            failures);
    list.pop_tails();
    require(printed_equals(list, "[1]"), "pop_tails removes the last element",
            failures);

    IntList empty_list;
    require_throws<std::logic_error>([&empty_list] { empty_list.pop_heads(); },
                                     "pop_heads on an empty list", failures);
    require_throws<std::logic_error>([&empty_list] { empty_list.pop_tails(); },
                                     "pop_tails on an empty list", failures);
}

void check_random_filling(int& failures) {
    const IntList first(5, 10, 20, 42U);
    const IntList second(5, 10, 20, 42U);
    require(first.size() == 5, "random filling uses the requested count", failures);

    std::ostringstream first_stream;
    std::ostringstream second_stream;
    first_stream << first;
    second_stream << second;
    require(first_stream.str() == second_stream.str(),
            "the same seed gives the same sequence", failures);

    bool in_range = true;
    for (std::size_t index = 0; index < first.size(); ++index) {
        if (first[index] < 10 || first[index] > 20) {
            in_range = false;
        }
    }
    require(in_range, "random values stay inside the given range", failures);

    IntList empty_random(0, 10, 20, 1U);
    require(empty_random.empty(), "zero count gives an empty random list",
            failures);

    require_throws<std::invalid_argument>(
        [] { const IntList broken(3, 10, 1, 1U); (void)broken; },
        "random filling with a wrong range", failures);
}

void check_copy_and_assignment(int& failures) {
    IntList source;
    source.push_tail(1);
    source.push_tail(2);
    source.push_tail(3);

    IntList copy(source);
    require(printed_equals(copy, "[1, 2, 3]"), "the copy keeps the values", failures);
    require(copy.head() != source.head(), "the copy owns its own nodes", failures);

    copy[0] = 100;
    require(source[0] == 1, "changing the copy does not change the source",
            failures);

    IntList assigned;
    assigned.push_tail(-1);
    assigned = source;
    require(printed_equals(assigned, "[1, 2, 3]"), "assignment copies the values",
            failures);
    assigned.push_tail(4);
    require(source.size() == 3, "changing the target does not change the source",
            failures);

    IntList& self = assigned;
    assigned = self;
    require(printed_equals(assigned, "[1, 2, 3, 4]"), "self-assignment keeps the list",
            failures);
}

void check_list_insertion(int& failures) {
    IntList target;
    target.push_tail(3);

    IntList appendix;
    appendix.push_tail(4);
    appendix.push_tail(5);
    target.push_tail(appendix);
    require(printed_equals(target, "[3, 4, 5]"), "push_tail appends a list",
            failures);
    require(printed_equals(appendix, "[4, 5]"), "push_tail leaves the source intact",
            failures);

    target.push_head(appendix);
    require(printed_equals(target, "[4, 5, 3, 4, 5]"),
            "push_head prepends a list in the original order", failures);

    require_throws<std::invalid_argument>(
        [&target] { target.push_tail(target); }, "push_tail of the list into itself",
        failures);
    require_throws<std::invalid_argument>(
        [&target] { target.push_head(target); }, "push_head of the list into itself",
        failures);
}

void check_index_access(int& failures) {
    IntList list;
    list.push_tail(10);
    list.push_tail(20);
    list.push_tail(30);

    require(list[0] == 10, "index access reads the first element", failures);
    require(list[2] == 30, "index access reads the last element", failures);

    list[1] = 25;
    require(printed_equals(list, "[10, 25, 30]"), "index access writes an element",
            failures);

    const IntList& read_only = list;
    require(read_only[1] == 25, "const index access reads an element", failures);
    require_throws<std::out_of_range>([&list] { list[list.size()] = 0; },
                                      "index access outside the list", failures);
    require_throws<std::out_of_range>([&read_only] { (void)read_only[3]; },
                                      "const index access outside the list",
                                      failures);
}

void check_deletion(int& failures) {
    IntList list;
    for (int value = 1; value <= 5; ++value) {
        list.push_tail(value);
    }
    list.push_tail(3);

    const std::size_t removed = list.delete_node(3);
    require(removed == 2, "delete_node removes every matching node", failures);
    require(printed_equals(list, "[1, 2, 4, 5]"), "delete_node keeps other nodes",
            failures);

    list.delete_node(1);
    require(printed_equals(list, "[2, 4, 5]"), "delete_node removes the head",
            failures);

    list.delete_node(5);
    require(printed_equals(list, "[2, 4]"), "delete_node removes the tail", failures);
    list.push_tail(6);
    require(printed_equals(list, "[2, 4, 6]"),
            "the tail is valid after deleting the last node", failures);

    require(list.delete_node(99) == 0, "delete_node of an absent value removes nothing",
            failures);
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
        require_throws<std::logic_error>([&cyclic] { cyclic.pop_heads(); },
                                         "popping from a cyclic list", failures);
        require_throws<std::logic_error>([&cyclic] { (void)cyclic.delete_node(2); },
                                         "deleting from a cyclic list", failures);

        const IntList copy(cyclic);
        require(!aisd::has_cycle(copy), "a copy of a cyclic list is linear", failures);
        require(printed_equals(copy, "[1, 2, 3, 4]"), "the copy keeps the values",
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

}  // namespace

int main() {
    int failures = 0;
    check_empty_list(failures);
    check_push_and_pop(failures);
    check_random_filling(failures);
    check_copy_and_assignment(failures);
    check_list_insertion(failures);
    check_index_access(failures);
    check_deletion(failures);
    check_cycles(failures);

    if (failures == 0) {
        std::cout << "All checks passed.\n";
        return 0;
    }
    std::cout << "Failed checks: " << failures << '\n';
    return 1;
}
