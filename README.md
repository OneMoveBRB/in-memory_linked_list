[Русский](/README.md) | [English](/docs/README.en_EN.md)

# :chains: In-Memory Linked List

`array-backed` двусвязный список. В отличие от традиционного списка,
`IMList` хранит узлы и значения элементов в двух непрерывных массивах
и использует целочисленные индексы вместо указателей для соединения
узлов.

Библиотека предоставляет обобщённый интерфейс для элементов
фиксированного размера, двунаправленную итерацию, явное управление
`capacity`, уплотнение памяти и визуализацию в `Graphviz`.

## :jigsaw: Features

- Обобщённое хранение элементов размера, заданного при создании.
- Отсутствие выделения памяти на каждый элемент при вставке
  в доступную ёмкость или удалении.
- Амортизированная константная вставка и константное удаление
  по итератору для элементов фиксированного размера.
- Итераторы на основе индексов, сохраняющие действительность
  при росте ёмкости.
- Явное уплотнение, линеаризация и сжатие.
- Константный поиск по логической позиции, когда список
  линеаризован.
- Непрозрачный публичный тип, проверка структурных инвариантов
  и экспорт в DOT.
- Модульные тесты на `GoogleTest`, модельные тесты и тесты сбоя
  выделения памяти.

## :rocket: Getting started

### Requirements

- Компилятор, совместимый с C11.
- `CMake` 3.16 или новее.
- Компилятор, совместимый с C++17, и `GoogleTest` для набора тестов.
  `CMake` использует установленный `GoogleTest`, если он доступен;
  иначе загружает его.
- `Graphviz` необязателен и нужен только для рендеринга DOT-файлов.

### Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build
```

Чтобы использовать `IMList` как зависимость в другом CMake-проекте:

```cmake
add_subdirectory(path/to/in_memory_list)
target_link_libraries(my_target PRIVATE in_memory_list)
```

Библиотека предоставляет свои публичные заголовки через CMake-цель
`imlist::imlist`.

### Example

```c
#include <stdio.h>

#include <imlist/imlist.h>

int main(void) {
    IMList* list = IMListCtor(4, sizeof(int));
    if (list == NULL) {
        return 1;
    }

    for (int value = 1; value <= 3; ++value) {
        if (IMListPushBack(list, &value) != IMLIST_OK) {
            IMListDtor(list);
            return 1;
        }
    }

    for (IMListIter iter = IMListBegin(list);
         iter != IMListEnd(list);
         iter = IMListNext(list, iter)) {
        const int* value = IMListConstValue(list, iter);
        printf("%d ", *value);
    }
    printf("\n");

    IMListDtor(list);
    return 0;
}
```

Output:

```text
1 2 3
```

Список копирует байты каждого вставленного значения в собственный
буфер. Поэтому локальную переменную, переданную в `IMListPushBack`,
можно изменять или она может выйти из области видимости после
вставки.

## :brain: Memory layout

Каждый узел содержит только два индекса, `next` и `prev`. Значения
хранятся отдельно, без указателя в каждом узле и без выделения
памяти для каждого значения.

```text
Физический индекс:   0       1       2       3       4
                   +-------+-------+-------+-------+-------+
nodes              | dummy |   A   | free  |   C   |   B   |
                   +-------+-------+-------+-------+-------+
                           |       |       |       |
                           v       v       v       v
                       +-------+-------+-------+-------+
values                 |   A   |unused |   C   |   B   |
                       +-------+-------+-------+-------+
Логический порядок:  dummy -> A -> B -> C -> dummy
Список свободных:    free_head -> 2 -> NIL
```

Индекс ноль — это циклический фиктивный узел (sentinel),
представляющий `IMListEnd(list)`. У фиктивного узла нет слота
для значения.

Для узла с физическим индексом `i > 0` его значение начинается
по адресу `values + (i - 1) * element_size`. Свободные слоты
связаны в отдельный список свободных и переиспользуются при вставке.
Размер и ёмкость не включают фиктивный узел.

При заполнении список растёт геометрически. Удаление элемента
не приводит к автоматическому сжатию буферов и не перемещает
другие элементы.

Физический индекс элемента не обязательно совпадает с его логической
позицией.

### Compaction and linearization

Обе операции сохраняют логический порядок элементов, но по-разному
организуют их физическое расположение:

```text
Исходно:      [dummy][ B ][free][ C ][free][ A ]
Логически:     A -> B -> C

Compact:      [dummy][ B ][ A ][ C ][free][free]
Логически:     A -> B -> C

Linearize:    [dummy][ A ][ B ][ C ][free][free]
Логически:     A -> B -> C
```

- `IMListCompact` перемещает занятые слоты в начало массивов
  без выделения новых буферов. Их физический порядок
  не гарантируется.
- `IMListLinearize` располагает занятые слоты в логическом порядке,
  что позволяет `IMListAt` напрямую находить логическую позицию.
- `IMListShrinkToFit` уменьшает ёмкость до размера; при необходимости
  сжатия буферы перестраиваются в логическом порядке.

## :books: Public API

Публичный интерфейс объявлен в `include/imlist/imlist.h`.

| Категория | Функции |
| --- | --- |
| Время жизни | `IMListCtor`, `IMListDtor`, `IMListClear` |
| Ёмкость | `IMListSize`, `IMListCapacity`, `IMListEmpty`, `IMListReserve`, `IMListShrinkToFit` |
| Итерация | `IMListBegin`, `IMListEnd`, `IMListBack`, `IMListNext`, `IMListPrev`, `IMListIterValid` |
| Доступ | `IMListValue`, `IMListConstValue`, `IMListAt` |
| Вставка | `IMListInsertBefore`, `IMListInsertAfter`, `IMListPushFront`, `IMListPushBack` |
| Удаление | `IMListErase`, `IMListPopFront`, `IMListPopBack` |
| Раскладка | `IMListCompact`, `IMListLinearize` |
| Обход | `IMListForEach` |

### Iterators and insertion positions

`IMListIter` — это физический индекс узла, связанный с конкретным
списком. Это не логическая позиция, начинающаяся с нуля.

- Итерация следует полуоткрытому диапазону `[Begin, End)`.
- Для пустого списка `Begin == End`.
- `IMListBack` и `IMListPrev(list, IMListEnd(list))` возвращают
  последний элемент, или End, если список пуст.
- `IMListAt(list, position)` использует логическую позицию с нуля
  и возвращает End, если она вне диапазона.
- `IMListInsertBefore(list, IMListEnd(list), ...)` добавляет элемент
  в конец; вставка после End недопустима.
- Операции вставки и удаления принимают необязательные выходные
  параметры для итератора вставленного элемента или логического
  преемника удалённого элемента. Они записываются только при успехе
  и должны указывать на память вне списка.

### Iterator and pointer invalidation

| Операция | Существующие итераторы элементов | Существующие указатели на значения |
| --- | --- | --- |
| Insert без роста | Сохраняются | Сохраняются |
| Insert с ростом | Сохраняются | Могут быть инвалидированы |
| Erase / Pop | Инвалидируется только удалённый элемент | Инвалидируется только удалённый элемент |
| Reserve | Сохраняются | Могут быть инвалидированы |
| Compact / Linearize / ShrinkToFit | Могут быть инвалидированы | Могут быть инвалидированы |
| Clear / Dtor | Все инвалидируются | Все инвалидируются |

Сохраняйте итераторы, а не указатели на значения, через операции,
вызывающие рост буфера, и заново получайте указатели на значения
после них.

Итераторы — это сырые индексы: `IMListIterValid` проверяет текущую
занятость слота, а не идентичность элемента.

## :file_folder: Project structure

```text
.
├── CMakeLists.txt
├── README.md
├── example/
│   └── main.c
├── include/
│   └── imlist/
│       ├── imlist.h
│       └── debug.h
├── src/
│   ├── imlist.c
│   ├── internal.h
│   └── debug.c
└── tests/
    ├── CMakeLists.txt
    ├── imlist_test.cpp
    └── allocation_test.cpp
```

Публичные заголовки предоставляют API, не раскрывая внутренние
структуры узла или списка. Основные алгоритмы реализованы в одном
C-файле трансляции `src/imlist.c`; отладочный модуль `src/debug.c`
отделён.

## :mag: Debugging and visualization

Отладочный интерфейс объявлен в `include/imlist/debug.h`.

- `IMListVerify(list)` проверяет активный список, список свободных,
  границы индексов, размер, ёмкость и инварианты линеаризации.
- `IMListWriteDot(list, "list.dot")` экспортирует физические узлы
  и их связи в формате `Graphviz DOT`. Возвращает ноль при успехе.

Отрендерить сгенерированный файл с помощью Graphviz:

```sh
dot -Tsvg list.dot -o list.svg
```

Дамп включает фиктивный узел, активные и свободные слоты, head, tail,
free head и связи next/prev.

## :test_tube: Testing

```sh
cmake -B build-debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
```

Для `AddressSanitizer` и `UndefinedBehaviorSanitizer` с `GCC` или
`Clang`:

```sh
cmake -B build-sanitize -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON -DIMLIST_ENABLE_SANITIZERS=ON
cmake --build build-sanitize
ctest --test-dir build-sanitize --output-on-failure
```
