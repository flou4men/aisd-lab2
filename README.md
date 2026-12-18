# Лабораторная работа №2 «Списки» — вариант 13

По таблице распределения вариантов вариант **13** означает:

| Параметр | Значение |
| --- | --- |
| Тип списка | **1** — односвязный линейный связный список |
| Задачи | **(1; 4)** |
| Выбранная задача | **базовая 1**: проверить, есть ли в списке циклы, и печатать список корректно, даже если он зациклен |

Повышенная задача 4 (путь к файлу в виде списка) в работе не реализуется: по условию
достаточно решить задачу базового **или** повышенного уровня.

## Возможности программы

* шаблонный класс `aisd::LinkedList<T>` — односвязный линейный список, который сам
  владеет своими узлами и управляет выделенной памятью;
* копирование и присваивание с независимой копией узлов (deep copy), безопасное
  самоприсваивание;
* все обязательные методы: `push_tail`, `push_head`, `pop_heads`, `pop_tails`,
  `delete_node`, `operator[]` в константной и неконстантной версиях, вывод через
  перегруженный `operator<<`;
* конструктор случайного заполнения с настраиваемым зерном (`seed`) и диапазоном;
* исключения `std::out_of_range`, `std::invalid_argument`, `std::logic_error` из
  `<stdexcept>` при некорректных аргументах и состояниях;
* поиск циклов алгоритмом Флойда («черепаха и заяц») — функция `aisd::has_cycle()`
  находится **вне класса**, в отдельном заголовочном файле;
* корректная печать и корректное уничтожение зацикленного списка (без бесконечного
  вывода и без бесконечного `delete`);
* интерактивное меню для проверки всех операций через `std::cin` / `std::cout`;
* набор самопроверок (`aisd_lab2_checks`) и интеграция с CTest.

## Состав проекта

| Файл | Назначение |
| --- | --- |
| `include/node.hpp` | шаблонная структура `Node<T>` — узел списка |
| `include/linked_list.hpp` | шаблонный класс `LinkedList<T>`: хранение, вставка, удаление, доступ по индексу, вывод |
| `include/list_tasks.hpp` | решение задачи варианта: `has_cycle`, `make_cycle`, `break_cycle` |
| `src/main.cpp` | консольное меню и демонстрация всех операций |
| `tests/checks.cpp` | самопроверки класса и задачи |
| `CMakeLists.txt` | сборка через CMake (MSVC и GCC/Clang) |
| `aisd_lab2.sln`, `*.vcxproj` | готовое решение для Visual Studio 2026 |
| `.clang-format` | зафиксированный единый стиль кода |
| `.gitignore` | в репозиторий попадают только исходники и файлы проекта |

## Сборка и запуск в Visual Studio 2026

1. Открыть `aisd_lab2.sln` (двойной щелчок).
2. Выбрать конфигурацию `Debug` или `Release` и платформу `x64`.
3. Проект `aisd_lab2` — консольная программа с меню; запуск по `F5` / `Ctrl+F5`.
   Если стартовым оказался другой проект, назначить `aisd_lab2` стартовым через
   контекстное меню «Set as Startup Project».
4. Проект `aisd_lab2_checks` — самопроверки, при успехе печатает
   `All checks passed.` и возвращает код 0.

Проектные файлы уже настроены под требования работы: платформа x64, toolset `v145`
(Visual Studio 2026, MSVC 14.51), стандарт C++17, уровень предупреждений `/W4`,
`/permissive-` и `/utf-8`. Артефакты сборки складываются в `bin/` и `obj/` и в
репозиторий не попадают.

## Сборка через CMake

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
.\build\Release\aisd_lab2.exe
ctest --test-dir build -C Release --output-on-failure
```

Для GCC и Clang в `CMakeLists.txt` прописан набор флагов из требований:
`-Wall -Wextra -Wconversion -Wpedantic`; для MSVC — `/W4 /permissive-`:

```bash
cmake -S . -B build-gcc
cmake --build build-gcc
./build-gcc/aisd_lab2
```

## Класс `LinkedList<T>`

```cpp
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

    T& operator[](std::size_t index);
    const T& operator[](std::size_t index) const;

    std::size_t size() const noexcept;
    bool empty() const noexcept;
    const Node<T>* head() const noexcept;

    void clear() noexcept;
    void swap(LinkedList& other) noexcept;
};
```

Поведение при некорректных ситуациях:

| Ситуация | Исключение |
| --- | --- |
| индекс вне `[0, size())` | `std::out_of_range` |
| `pop_heads` / `pop_tails` по пустому списку | `std::logic_error` |
| `push_tail(list)` / `push_head(list)` списка самого в себя | `std::invalid_argument` |
| случайное заполнение при `min_value > max_value` | `std::invalid_argument` |
| изменение структуры зацикленного списка | `std::logic_error` |

## Задача варианта: циклы в списке

Решение находится вне класса (`include/list_tasks.hpp`):

* `bool has_cycle(const LinkedList<T>& list)` — алгоритм Флойда: медленный указатель
  идёт на один узел, быстрый — на два. Если быстрый дошёл до конца, цикла нет; если
  указатели встретились, цикл есть. O(n) по времени и O(1) по памяти.
* `void make_cycle(LinkedList<T>& list, std::size_t index)` — связывает хвост списка с
  узлом `index`, чтобы получить зацикленный список для демонстрации.
* `void break_cycle(LinkedList<T>& list) noexcept` — восстанавливает линейную форму.

Почему зацикленный список печатается и уничтожается корректно:

* класс хранит количество элементов `size_`, и `operator<<` печатает ровно `size_`
  значений, поэтому цикл не приводит к бесконечному выводу;
* деструктор и `clear()` удаляют ровно `size_` узлов, не разыменовывая ссылку
  последнего узла, поэтому `delete` не зацикливается;
* копия зацикленного списка получается линейной: копируются значения, а не указатели;
* структурные операции над зацикленным списком запрещены и бросают `std::logic_error`,
  чтобы инварианты (хвост, счётчик) не разрушались.

## Меню программы

```
 1 - print the list
 2 - push an element to the head
 3 - push an element to the tail
 4 - push a copy of the list to the head
 5 - push a copy of the list to the tail
 6 - pop the head element
 7 - pop the tail element
 8 - delete every node with a given value
 9 - read an element by index
10 - write an element by index
11 - copy the list (copy constructor) and compare
12 - refill the list with random values
13 - practical task: cycle detection and safe printing
14 - incorrect operations and exceptions
15 - show this menu again
 0 - exit
```

Пример работы (пункт 13 — задача варианта):

```
initial list: [29, 78, 47, 96, 97, 96, 18, 73]
choice: 13
source list: [29, 78, 47, 96, 97, 96, 18, 73]
has_cycle(source): false
cycle target index: 2
cyclic list: [29, 78, 47, 96, 97, 96, 18, 73] (size 8)
has_cycle(cyclic): true
copy of the cyclic list: [29, 78, 47, 96, 97, 96, 18, 73], has_cycle: false
error: LinkedList: the list is cyclic, mutation is not allowed
after break_cycle: [29, 78, 47, 96, 97, 96, 18, 73], has_cycle: false
```

## Соответствие требованиям работы

| Требование | Как выполнено |
| --- | --- |
| 1. Компиляция без предупреждений при максимальном уровне | `/W4` для MSVC (в `.vcxproj` и в `CMakeLists.txt`), `-Wall -Wextra -Wconversion -Wpedantic` для GCC/Clang; проекты собираются с нулём предупреждений |
| 2. Без глобальных переменных | глобальных переменных нет; есть только `constexpr`-константы в `main.cpp` |
| 3. Только английский язык в коде | все идентификаторы, строки вывода и сообщения исключений — на английском |
| 4. Комментарии на блок, а не на каждую строку | один краткий комментарий на смысловой блок |
| 5. Единый стиль | `snake_case` для функций, методов, переменных и файлов, `PascalCase` для классов и структур, `kPascalCase` для констант; стиль зафиксирован в `.clang-format` |
| 6. Git-репозиторий с историей и `.gitignore` | локальный репозиторий в каталоге проекта, серия содержательных коммитов, `.gitignore` исключает `build/`, `bin/`, `obj/`, `.vs/` и объектные файлы |
| Общие: без контейнеров STL | используются только собственные узлы и указатели; `std::ostringstream` встречается только в самопроверках для сравнения текста, в самой программе его нет |
| Общие: класс копируемый и владеет ресурсом | конструктор копирования, оператор присваивания (copy-and-swap), деструктор, `clear()` |
| Общие: исключения через `<stdexcept>` | `std::out_of_range`, `std::invalid_argument`, `std::logic_error` |
| Общие: ввод-вывод только `std::cin` / `std::cout` | весь ввод и вывод программы идёт через `std::cin` и `std::cout` |
| Общие: решение задачи вне класса | `has_cycle`, `make_cycle`, `break_cycle` — свободные функции в `list_tasks.hpp` |

## Самопроверки

`tests/checks.cpp` проверяет: пустой список, порядок вставки, удаление с головы и
хвоста, воспроизводимость случайного заполнения, границы диапазона, копирование и
присваивание (включая самоприсваивание), добавление списка к списку, доступ по
индексу, удаление всех совпадающих узлов, обнаружение циклов (включая цикл из одного
узла), печать и уничтожение зацикленного списка, а также все исключения.

Запуск:

```powershell
.\bin\x64\Release\aisd_lab2_checks.exe
# All checks passed.
```

## История разработки

Репозиторий собран по шагам, каждый коммит — законченный этап:

1. `Set up CMake build with strict warning levels and ignore rules` — сборка и правила
   `.gitignore`;
2. `Implement node and linked list storage with push, pop and printing` — узел, хранилище,
   вставка, удаление, печать;
3. `Add copy constructor, assignment, indexed access and node deletion` — копирование,
   присваивание, доступ по индексу, удаление по значению;
4. `Add cycle detection with Floyd algorithm and cycle-safe list handling` — задача варианта;
5. `Implement interactive console menu for all list operations` — меню;
6. `Add self-check executable with CTest integration` — самопроверки;
7. `Add Visual Studio 2026 solution and project files` — решение и проекты;
8. `Enable explicit C++ exception handling in MSVC compiler settings` — `/EHsc` в настройках;
9. `Add declared code style configuration` — `.clang-format`;
10. `Document variant, requirements, build steps and usage` — документация.
