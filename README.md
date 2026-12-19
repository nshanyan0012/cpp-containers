# cpp-containers — Generic Containers from Scratch (C++17)

Header-only implementations of two classic containers, written to understand what the STL does under the hood.

## `ctr::Vector<T>`
A dynamic array compatible with `std::vector`'s core interface.
- Separates **allocation from construction** (`operator new` + placement new, `std::destroy_n`)
- **Rule of five**: copy / move constructors and assignments, destructor
- **Move semantics** and `std::move_if_noexcept` during growth → strong exception guarantee
- Copy-and-swap assignment
- `emplace_back` with perfect forwarding (`Args&&...`), safe for self-references (`v.push_back(v[0])`)
- Random-access iterators → works with `std::sort`, `std::find`, `std::accumulate`, range-for
- Supports move-only types (`Vector<std::unique_ptr<T>>`)

## `ctr::LRUCache<Key, Value>`
Least-Recently-Used cache with **O(1)** `get`, `put` and `erase`.
- `std::list` keeps recency order, `std::unordered_map` maps keys to list nodes
- Hits are moved to the front with `list::splice` (no allocation)
- Eviction callback (`std::function`), hit / miss statistics
- `getOrCompute(key, factory)` for memoisation

```cpp
ctr::LRUCache<std::string, Image> cache(100);
cache.put("logo.png", loadImage("logo.png"));
if (Image* img = cache.get("logo.png")) draw(*img);
```

## Build & test
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
./build/demo
```

Tests count live objects to verify there are no leaks or double destructions, and the whole
suite runs clean under AddressSanitizer and UndefinedBehaviorSanitizer:
```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan && ctest --test-dir build-asan
```

## Concepts used
Class templates, variadic templates, perfect forwarding, RAII, rule of five, move semantics,
exception safety, iterators, STL containers and algorithms.
