import std;
using namespace std;

template<typename T>
struct Node
{
	T val;
	Node* next;

	Node(T value)
	{
		this->val = value;
		this->next = nullptr;
	}
};

template<typename T>
class LinkedList
{
private:
	Node<T>* head = nullptr;
	Node<T>* tail = nullptr;
	int count = 0;
	bool cycled = false;

	Node<T>* node_at(int index) const
	{
		Node<T>* cur = head;
		for (int i = 0; i < index; i++)
		{
			cur = cur->next;
		}
		return cur;
	}

	void check_linear() const
	{
		if (cycled)
		{
			throw logic_error("LinkedList: mutation of a cyclic list is not allowed");
		}
	}

public:
	LinkedList() = default;

	LinkedList(const LinkedList& other)
	{
		for (int i = 0; i < other.count; i++)
		{
			push_tail(other[i]);
		}
	}

	LinkedList(int elements, T min_value, T max_value, unsigned int seed)
	{
		if (elements < 0 || max_value < min_value)
		{
			throw invalid_argument("LinkedList: invalid constructor arguments");
		}
		mt19937 generator(seed);
		if constexpr (is_integral_v<T>)
		{
			uniform_int_distribution<long long> distribution(static_cast<long long>(min_value), static_cast<long long>(max_value));
			for (int i = 0; i < elements; i++)
			{
				push_tail(static_cast<T>(distribution(generator)));
			}
		}
		else if constexpr (is_floating_point_v<T>)
		{
			uniform_real_distribution<double> distribution(static_cast<double>(min_value), static_cast<double>(max_value));
			for (int i = 0; i < elements; i++)
			{
				push_tail(static_cast<T>(distribution(generator)));
			}
		}
		else
		{
			static_assert(is_arithmetic_v<T>, "Random filling requires an arithmetic type");
		}
	}

	~LinkedList()
	{
		clear();
	}

	LinkedList& operator=(const LinkedList& other)
	{
		if (this != &other)
		{
			LinkedList temp(other);
			swap(head, temp.head);
			swap(tail, temp.tail);
			swap(count, temp.count);
			swap(cycled, temp.cycled);
		}
		return *this;
	}

	void push_tail(T value)
	{
		check_linear();
		Node<T>* node = new Node<T>(value);
		if (!head)
		{
			head = node;
		}
		else
		{
			tail->next = node;
		}
		tail = node;
		count++;
	}

	void push_tail(const LinkedList& other)
	{
		if (this == &other)
		{
			throw invalid_argument("LinkedList: cannot append a list to itself");
		}
		for (int i = 0; i < other.count; i++)
		{
			push_tail(other[i]);
		}
	}

	void push_head(T value)
	{
		check_linear();
		Node<T>* node = new Node<T>(value);
		node->next = head;
		head = node;
		if (!tail)
		{
			tail = node;
		}
		count++;
	}

	void push_head(const LinkedList& other)
	{
		if (this == &other)
		{
			throw invalid_argument("LinkedList: cannot prepend a list to itself");
		}
		for (int i = other.count - 1; i >= 0; i--)
		{
			push_head(other[i]);
		}
	}

	void pop_heads()
	{
		check_linear();
		if (!head)
		{
			throw logic_error("pop_heads: the list is empty");
		}
		Node<T>* old_head = head;
		head = head->next;
		delete old_head;
		count--;
		if (!head)
		{
			tail = nullptr;
		}
	}

	void pop_tails()
	{
		check_linear();
		if (!head)
		{
			throw logic_error("pop_tails: the list is empty");
		}
		if (head == tail)
		{
			delete head;
			head = nullptr;
			tail = nullptr;
			count = 0;
			return;
		}
		Node<T>* new_tail = node_at(count - 2);
		delete tail;
		new_tail->next = nullptr;
		tail = new_tail;
		count--;
	}

	void delete_node(T value)
	{
		check_linear();
		while (head && head->val == value)
		{
			pop_heads();
		}
		Node<T>* cur = head;
		while (cur && cur->next)
		{
			if (cur->next->val == value)
			{
				Node<T>* deleted = cur->next;
				cur->next = deleted->next;
				if (deleted == tail)
				{
					tail = cur;
				}
				delete deleted;
				count--;
			}
			else
			{
				cur = cur->next;
			}
		}
	}

	T& operator[](int index)
	{
		if (index < 0 || index >= count)
		{
			throw out_of_range("LinkedList: index is out of range");
		}
		return node_at(index)->val;
	}

	const T& operator[](int index) const
	{
		if (index < 0 || index >= count)
		{
			throw out_of_range("LinkedList: index is out of range");
		}
		return node_at(index)->val;
	}

	int size() const
	{
		return count;
	}

	bool empty() const
	{
		return count == 0;
	}

	void make_cycle(int index)
	{
		if (!head)
		{
			throw logic_error("make_cycle: the list is empty");
		}
		if (index < 0 || index >= count)
		{
			throw out_of_range("make_cycle: index is out of range");
		}
		if (cycled)
		{
			return;
		}
		tail->next = node_at(index);
		cycled = true;
	}

	void break_cycle()
	{
		if (cycled)
		{
			tail->next = nullptr;
			cycled = false;
		}
	}

	void clear()
	{
		if (!head)
		{
			return;
		}
		tail->next = nullptr;
		Node<T>* cur = head;
		while (cur)
		{
			Node<T>* next = cur->next;
			delete cur;
			cur = next;
		}
		head = nullptr;
		tail = nullptr;
		count = 0;
		cycled = false;
	}

	friend ostream& operator<<(ostream& out, const LinkedList& list)
	{
		const Node<T>* cur = list.head;
		out << '[';
		for (int i = 0; i < list.count; i++)
		{
			if (i > 0)
			{
				out << ", ";
			}
			out << cur->val;
			cur = cur->next;
		}
		return out << ']';
	}

	template<typename U>
	friend bool has_cycle(const LinkedList<U>& list);
};

// Задача варианта 13: проверка циклов. Решение находится вне класса.
template<typename T>
bool has_cycle(const LinkedList<T>& list)
{
	const Node<T>* slow = list.head;
	const Node<T>* fast = list.head;
	while (fast && fast->next)
	{
		slow = slow->next;
		fast = fast->next->next;
		if (slow == fast)
		{
			return true;
		}
	}
	return false;
}

int main()
{
	int elements = 0;
	cout << "Enter the number of elements: ";
	if (!(cin >> elements) || elements < 1)
	{
		cout << "Invalid number of elements" << endl;
		return 1;
	}

	LinkedList<int> numbers(elements, 1, 100, 2026);
	cout << "List: " << numbers << endl;
	cout << "Has cycle: " << boolalpha << has_cycle(numbers) << endl;

	int index = 0;
	cout << "Enter the index to link the tail with: ";
	if (!(cin >> index) || index < 0 || index >= elements)
	{
		cout << "Invalid index" << endl;
		return 1;
	}

	LinkedList<int> cyclic(numbers);
	cyclic.make_cycle(index);
	cout << "Cyclic list: " << cyclic << endl;
	cout << "Has cycle: " << has_cycle(cyclic) << endl;

	try
	{
		cyclic.push_tail(0);
	}
	catch (const exception& error)
	{
		cout << "Error: " << error.what() << endl;
	}

	cyclic.break_cycle();
	cout << "After break_cycle: " << cyclic << endl;
	cout << "Has cycle: " << has_cycle(cyclic) << endl;

	numbers.push_head(0);
	numbers.push_tail(101);
	cout << "After push_head and push_tail: " << numbers << endl;

	numbers.pop_heads();
	numbers.pop_tails();
	cout << "After pop_heads and pop_tails: " << numbers << endl;

	numbers.delete_node(50);
	cout << "After delete_node(50): " << numbers << endl;

	LinkedList<int> copy(numbers);
	copy[0] = -1;
	cout << "Copy: " << copy << endl;
	cout << "Original: " << numbers << endl;

	LinkedList<int> extra;
	extra.push_tail(7);
	extra.push_head(8);
	numbers.push_tail(extra);
	numbers.push_head(extra);
	cout << "After push_tail(list) and push_head(list): " << numbers << endl;

	return 0;
}
