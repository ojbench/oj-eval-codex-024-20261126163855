# Deque implementation

`deque.hpp` implements the course interface using a power-of-two circular
array of owning element pointers. Random access and iterator arithmetic take
O(1); end insertion takes amortized O(1), end removal takes O(1), and middle
insertion/removal take O(min(position, size - position)). Storage is O(peak
size), released by clear or destruction. Elements need no default constructor
or assignment operator. Copy construction cleans up on failure; assignment
uses copy-and-swap. Insertion copies its argument before changing the deque.

Iterators contain a container pointer and a logical index. Mutations can
invalidate iterators; references to surviving elements remain stable.

The unmodified support headers and tests/data originate from
https://github.com/ACMClassCourse-2025/STLite-ACM-2026/tree/main/deque .
The additional exception safety test covers failed copies and aliased insertion.

Build and run the supplied tests:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

The root build creates the requested `code` executable from the first course
test. The live problem 3027 accepts C++ header submissions, so submit
`deque.hpp` using the repaired client with `--language cpp`.
