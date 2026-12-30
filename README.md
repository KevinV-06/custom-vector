# custom-vector

An allocator-aware C++20 `std::vector` clone, written from scratch to learn how containers manage raw memory, object lifetimes, and allocators.

> This is a learning project, not a drop-in replacement for `std::vector`.

## Contents

- [Features](#features)
- [Usage](#usage)
- [Using a custom allocator](#using-a-custom-allocator)
- [Design notes](#design-notes)
- [Complexity](#complexity)
- [Testing](#testing)
- [Building](#building)
- [Project structure](#project-structure)
- [Limitations](#limitations)
- [Roadmap](#roadmap)
- [AI assistance](#ai-assistance)

## Features

`Vector<T, Alloc = std::allocator<T>>`

| Category | Members |
|---|---|
| Construction | default, allocator, size, size and value, `std::initializer_list`, copy, move |
| Assignment | copy (copy-and-swap), move (`noexcept`) |
| Element access | `operator[]`, `at`, `front`, `back`, `data` |
| Iterators | `begin`, `end`, `cbegin`, `cend` (raw pointers) |
| Capacity | `size`, `capacity`, `empty`, `max_size`, `reserve`, `shrink_to_fit` |
| Modifiers | `push_back`, `emplace_back`, `pop_back`, `clear`, `resize`, `insert`, `erase`, `swap` |
| Comparison | `==`, `!=`, `<` |
| Allocator | `get_allocator` |

## Usage

```cpp
#include <iostream>
#include "vector.h"

Vector<int> v{1, 2, 3};
v.push_back(4);
v.emplace_back(5);
v.insert(v.begin(), 0);
v.erase(v.begin() + 1);
v.resize(8, -1);
v.shrink_to_fit();

for (int x : v) {
    std::cout << x << ' ';
}
```

Braces and parentheses choose different constructors, as with `std::vector`:

```cpp
Vector<int> a(3, 7);
Vector<int> b{3, 7};
```

`a` holds three sevens. `b` holds the two elements `3` and `7`.

## Using a custom allocator

Every allocation, construction, destruction, and deallocation goes through `std::allocator_traits`, so any conforming allocator works. Pass the allocator type as the second template argument, and pass an instance to the constructor if it has state.

```cpp
template <typename T>
struct CountingAllocator {
    using value_type = T;

    CountingAllocator() = default;

    template <typename U>
    CountingAllocator(const CountingAllocator<U>&) noexcept {}

    T* allocate(std::size_t n) {
        ++allocations;
        return static_cast<T*>(::operator new(n * sizeof(T)));
    }

    void deallocate(T* p, std::size_t) noexcept {
        ::operator delete(p);
    }

    inline static int allocations = 0;
};

template <typename T, typename U>
bool operator==(const CountingAllocator<T>&, const CountingAllocator<U>&) {
    return true;
}

Vector<int, CountingAllocator<int>> v;
```

For an allocator with state, construct the vector with an instance:

```cpp
Vector<int, MyAllocator<int>> v(my_allocator);
```

The allocator is chosen when the vector is constructed and stays with it. See [Limitations](#limitations) for what that means for assignment and `swap`.

## Design notes

- **Raw memory versus live objects.** Only the slots in `[0, size)` hold constructed objects. Elements are created with `traits::construct`, ended with `traits::destroy`, and the whole block is released with `traits::deallocate` using the exact capacity it was allocated with.
- **Exception-safe reallocation.** Growth allocates a new block and relocates elements with `std::move_if_noexcept`. If a copy throws partway through, the new block is cleaned up and the vector is left unchanged. `reserve` and `shrink_to_fit` share one `reallocate` helper.
- **Aliasing.** `push_back`, `emplace_back`, `insert`, and `resize` copy the incoming value before any reallocation, so passing an element of the same vector (for example `v.push_back(v[0])`) is safe.
- **Cheap moves.** The move constructor takes over the pointer, size, capacity, and allocator, and moves no elements.
- **Rule of Five.** Copy assignment uses copy-and-swap. The move operations are `noexcept`, so containers of `Vector` relocate by moving.
- **`emplace_back`.** Uses perfect forwarding (`Args&&...` with `std::forward`) to construct the element in place.
- **Layout.** `vector.h` declares the class and includes `vector.cpp` at the bottom, which holds the template definitions.

## Complexity

| Operation | Cost |
|---|---|
| `operator[]`, `at`, `front`, `back`, `data` | O(1) |
| `push_back`, `emplace_back` | amortized O(1) |
| `pop_back`, `swap`, move construction | O(1) |
| `insert`, `erase` | O(n) |
| `reserve`, `shrink_to_fit`, `resize` | O(n) |
| copy construction, copy assignment | O(n) |

Growth doubles the capacity, starting from 1.

## Testing

Tests use Catch2 (v3.5.2, fetched by CMake) and currently total 78 test cases and 432 assertions.

- A lifetime-tracking `Counted` type counts constructions, copies, moves, assignments, and destructions. The tests use it to check that nothing leaks and that operations move instead of copy when they should.
- Types that throw on a chosen copy test exception safety during growth, fill construction, and `resize`.
- Aliasing tests use `Vector<std::string>` with a long string to avoid the small-string optimization, so a dangling reference would show up.
- The test executable is built with AddressSanitizer (`/fsanitize=address` on MSVC).

## Building

Requirements: a C++20 compiler and CMake 3.20 or newer.

Developed and tested with Visual Studio and MSVC on Windows ARM64:

1. Open the folder in Visual Studio.
2. Select the ARM64 Debug configuration.
3. Set the startup item to `vector_tests.exe` and run it.

Other compilers and platforms have not been tested yet.

## Project structure

```text
custom-vector/
├── CMakeLists.txt
├── CMakePresets.json
├── main.cpp
├── vector.h
├── vector.cpp
└── tests/
    └── vector_tests.cpp
```

## Limitations

- **Allocator propagation is not implemented.** Copy assignment, move assignment, and `swap` are only correct for allocators that always compare equal, like `std::allocator`. The `propagate_on_container_*` traits are ignored.
- `operator[]`, `front`, `back`, `pop_back`, and `erase` on an empty or out-of-range vector are undefined behavior, as in `std::vector`. Use `at` for bounds-checked access.
- Iterators are plain pointers. There are no reverse iterators.
- Not implemented: range constructors, range or initializer-list `insert`, `emplace`, `assign`.

## Roadmap

- [ ] An arena allocator, benchmarked against `std::allocator` and `std::pmr::monotonic_buffer_resource`
- [ ] Allocator propagation for assignment and `swap`
- [ ] Building and testing on Linux with GCC and Clang

## AI assistance

I wrote the implementation myself. I used Claude as a tutor to explain concepts (allocators, move semantics, exception safety) and to review my code. I wrote the lifetime-tracking `Counted` type and the early tests, and Claude generated most of the remaining tests, which I read, ran, and debugged. Design decisions and debugging of the vector itself are mine.
