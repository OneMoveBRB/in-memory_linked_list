# :chains: In-Memory Linked List

An array-backed, doubly linked list written in C11. Unlike a traditional linked
list, IMList stores its nodes and element values in two contiguous arrays and
uses integer indices instead of pointers to connect nodes.

The library provides a generic interface for fixed-size elements, bidirectional
iteration, explicit capacity management, memory compaction, and Graphviz
visualization.

## :jigsaw: Features

- Generic storage for elements of a size specified at construction.
- No per-element allocation when inserting into available capacity or erasing.
- Amortized constant-time insertion and constant-time erasure by iterator
  for fixed-size elements.
- Index-based bidirectional iterators that remain valid when capacity grows.
- Explicit compaction, linearization, and shrinking.
- Constant-time logical-position lookup when the list is linearized.
- Opaque public type, structural invariant verification, and DOT export.
- GoogleTest-based unit, model, and allocation-failure tests.

## :rocket: Getting started

### Requirements

- A C11-compatible compiler.
- CMake 3.16 or later.
- A C++17-compatible compiler and GoogleTest for the test suite.
  CMake uses an installed GoogleTest if available; otherwise it downloads it.
- Graphviz is optional and is only needed to render DOT files.

### Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build
```

To use IMList as a dependency in another CMake project:

```cmake
add_subdirectory(path/to/imlist)
target_link_libraries(my_target PRIVATE imlist::imlist)
```

The library exposes its public headers through the CMake target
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

The list copies the bytes of each inserted value into its own buffer.
The local variable passed to `IMListPushBack` can therefore be modified or
go out of scope after insertion.

## :brain: Memory layout

Each node contains only two indices, `next` and `prev`. Values are stored
separately, without a pointer in each node or an allocation for each value.

```text
Physical index:   0       1       2       3       4
               +-------+-------+-------+-------+-------+
nodes          | dummy |   A   | free  |   C   |   B   |
               +-------+-------+-------+-------+-------+
                           |       |       |       |
                           v       v       v       v
                       +-------+-------+-------+-------+
values                 |   A   |unused |   C   |   B   |
                       +-------+-------+-------+-------+
Logical order:  dummy -> A -> B -> C -> dummy
Free list:      free_head -> 2 -> NIL
```

Index zero is a circular sentinel and represents `IMListEnd(list)`.
The sentinel does not have a value slot.

For a node at physical index `i > 0`, its value begins at
`values + (i - 1) * element_size`. Free slots are linked in a separate free
list and reused on insertion. Size and capacity exclude the sentinel.

When full, the list grows geometrically. Erasing an element does not
automatically shrink the buffers or move other elements.

The physical index of an element is not necessarily its logical position.

### Compaction and linearization

Both operations preserve the logical order of elements, but organize their
physical layout differently:

```text
Original:     [dummy][ B ][free][ C ][free][ A ]
Logical:       A -> B -> C

Compact:      [dummy][ B ][ A ][ C ][free][free]
Logical:       A -> B -> C

Linearize:    [dummy][ A ][ B ][ C ][free][free]
Logical:       A -> B -> C
```

- `IMListCompact` moves occupied slots into the beginning of the arrays
  without allocating new buffers. Their physical order is not guaranteed.
- `IMListLinearize` arranges occupied slots in logical order, allowing
  `IMListAt` to locate a logical position directly.
- `IMListShrinkToFit` reduces capacity to size; when shrinking is needed,
  the buffers are rebuilt in logical order.

## :books: Public API

The public interface is declared in `include/imlist/imlist.h`.

| Category | Functions |
| --- | --- |
| Lifetime | `IMListCtor`, `IMListDtor`, `IMListClear` |
| Capacity | `IMListSize`, `IMListCapacity`, `IMListEmpty`, `IMListReserve`, `IMListShrinkToFit` |
| Iteration | `IMListBegin`, `IMListEnd`, `IMListBack`, `IMListNext`, `IMListPrev`, `IMListIterValid` |
| Access | `IMListValue`, `IMListConstValue`, `IMListAt` |
| Insertion | `IMListInsertBefore`, `IMListInsertAfter`, `IMListPushFront`, `IMListPushBack` |
| Erasure | `IMListErase`, `IMListPopFront`, `IMListPopBack` |
| Layout | `IMListCompact`, `IMListLinearize` |
| Traversal | `IMListForEach` |

### Iterators and insertion positions

An `IMListIter` is a physical node index associated with a particular list.
It is not a zero-based logical position.

- Iteration follows the half-open range `[Begin, End)`.
- For an empty list, `Begin == End`.
- `IMListBack` and `IMListPrev(list, IMListEnd(list))` return the last
  element, or End if the list is empty.
- `IMListAt(list, position)` uses a zero-based logical position and returns
  End if it is out of range.
- `IMListInsertBefore(list, IMListEnd(list), ...)` appends an element;
  inserting after End is invalid.
- Insert and erase operations accept optional output parameters for the
  inserted iterator or the logical successor of an erased element. These
  are written only on success and must point to storage outside the list.

### Iterator and pointer invalidation

| Operation | Existing element iterators | Existing value pointers |
| --- | --- | --- |
| Insert without growth | Preserved | Preserved |
| Insert with growth | Preserved | May be invalidated |
| Erase / Pop | Only erased element invalidated | Only erased element invalidated |
| Reserve | Preserved | May be invalidated |
| Compact / Linearize / ShrinkToFit | May be invalidated | May be invalidated |
| Clear / Dtor | All invalidated | All invalidated |

Keep iterators rather than value pointers across operations that grow the
buffer, and reacquire value pointers afterwards.

Iterators are raw indices: `IMListIterValid` checks current slot occupancy,
not the identity of an element. It cannot detect cross-list use or stale
iterators whose slots have been reused.

## :file_folder: Project structure

```text
.
├── CMakeLists.txt
├── README.md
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

The public headers expose the API without exposing the internal node or list
structures. Core algorithms are implemented in a single C translation unit;
the debugging module is separate.

## :mag: Debugging and visualization

The debugging interface is declared in `include/imlist/debug.h`.

- `IMListVerify(list)` checks the active list, free list, index bounds,
  size, capacity, and linearization invariants.
- `IMListWriteDot(list, "list.dot")` exports the physical nodes and their
  links in Graphviz DOT format. It returns zero on success.

Render the generated file with Graphviz:

```sh
dot -Tsvg list.dot -o list.svg
```

The dump includes the sentinel, active and free slots, head, tail, free head,
and next/previous links. Values are represented by their addresses because
the list does not know their types.

## :test_tube: Testing

```sh
cmake -B build-debug -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
```

For AddressSanitizer and UndefinedBehaviorSanitizer with GCC or Clang:

```sh
cmake -B build-sanitize -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON -DIMLIST_ENABLE_SANITIZERS=ON
cmake --build build-sanitize
ctest --test-dir build-sanitize --output-on-failure
```

The tests cover lifetime management, traversal, capacity changes, copying
values from the same list, all six-slot layouts, randomized operations against
a vector model, and DOT export. Allocation-failure tests use linker wrappers
when building a static library on Linux with GCC or Clang.

