#include "Vector.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <memory>
#include <numeric>
#include <string>

using ctr::Vector;

// Counts live objects to prove there are no leaks or double destructions.
struct Tracked {
    static inline int alive = 0;
    int value;
    explicit Tracked(int v = 0) : value(v) { ++alive; }
    Tracked(const Tracked& o) : value(o.value) { ++alive; }
    Tracked(Tracked&& o) noexcept : value(o.value) { ++alive; }
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&&) noexcept = default;
    ~Tracked() { --alive; }
};

static void testBasics() {
    Vector<int> v;
    for (int i = 0; i < 100; ++i) v.push_back(i);
    assert(v.size() == 100 && v.capacity() >= 100);
    assert(v[0] == 0 && v.back() == 99);
    v.pop_back();
    assert(v.size() == 99);

    bool threw = false;
    try { v.at(1000); } catch (const std::out_of_range&) { threw = true; }
    assert(threw);
}

static void testCopyAndMove() {
    Vector<std::string> a{"alpha", "beta", "gamma"};
    Vector<std::string> b = a;                 // copy
    assert(a == b);
    b[0] = "changed";
    assert(a[0] == "alpha");                   // deep copy

    Vector<std::string> c = std::move(a);      // move: steals the buffer
    assert(c.size() == 3 && a.empty() && a.capacity() == 0);

    a = c;                                     // copy-assign
    c = std::move(b);                          // move-assign
    assert(a.size() == 3 && c[0] == "changed");
}

static void testStlAlgorithms() {
    Vector<int> v{5, 3, 9, 1, 7};
    std::sort(v.begin(), v.end());
    assert(std::is_sorted(v.begin(), v.end()));
    assert(std::accumulate(v.begin(), v.end(), 0) == 25);
    assert(*std::find(v.begin(), v.end(), 9) == 9);
    v.erase(v.begin() + 1);
    assert((v == Vector<int>{1, 5, 7, 9}));
}

static void testMoveOnlyAndEmplace() {
    Vector<std::unique_ptr<int>> v;
    for (int i = 0; i < 10; ++i) v.emplace_back(std::make_unique<int>(i));
    assert(*v[9] == 9);
    v.shrink_to_fit();
    assert(v.capacity() == v.size());

    Vector<std::string> s{"x"};
    for (int i = 0; i < 5; ++i) s.push_back(s[0]);   // self-referencing push during growth
    assert(s.size() == 6 && s[5] == "x");
}

static void testNoLeaks() {
    {
        Vector<Tracked> v;
        for (int i = 0; i < 1000; ++i) v.emplace_back(i);
        Vector<Tracked> copy = v;
        copy.erase(copy.begin());
        copy.clear();
        assert(Tracked::alive == 1000);
    }
    assert(Tracked::alive == 0);
}

int main() {
    testBasics();
    testCopyAndMove();
    testStlAlgorithms();
    testMoveOnlyAndEmplace();
    testNoLeaks();
    std::cout << "All Vector tests passed\n";
    return 0;
}
