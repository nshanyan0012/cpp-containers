#include "LRUCache.hpp"
#include "Vector.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

int main() {
    // Vector works with standard algorithms and range-for.
    ctr::Vector<std::string> words{"stl", "templates", "raii", "move", "oop"};
    std::sort(words.begin(), words.end());
    std::cout << "sorted:";
    for (const auto& w : words) std::cout << ' ' << w;
    std::cout << '\n';

    // Quick push_back benchmark against std::vector.
    constexpr int N = 5'000'000;
    auto time = [](auto&& fn) {
        auto s = std::chrono::steady_clock::now();
        fn();
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - s).count();
    };
    auto mine = time([] { ctr::Vector<int> v; for (int i = 0; i < N; ++i) v.push_back(i); });
    auto stdv = time([] { std::vector<int> v; for (int i = 0; i < N; ++i) v.push_back(i); });
    std::cout << N << " push_backs: ctr::Vector " << mine << " ms, std::vector " << stdv << " ms\n";

    // LRU cache used to memoise an expensive function.
    ctr::LRUCache<int, unsigned long long> fibCache(128);
    std::function<unsigned long long(int)> fib = [&](int n) -> unsigned long long {
        if (n < 2) return static_cast<unsigned long long>(n);
        return fibCache.getOrCompute(n, [&](int k) { return fib(k - 1) + fib(k - 2); });
    };
    std::cout << "fib(90) = " << fib(90) << "  (cache hits: " << fibCache.hits()
              << ", misses: " << fibCache.misses() << ")\n";
    return 0;
}
