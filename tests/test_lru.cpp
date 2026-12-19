#include "LRUCache.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using ctr::LRUCache;

static void testEvictionOrder() {
    LRUCache<int, std::string> cache(2);
    cache.put(1, "one");
    cache.put(2, "two");
    assert(cache.get(1));          // 1 becomes most recent
    cache.put(3, "three");         // evicts 2
    assert(!cache.contains(2));
    assert(cache.contains(1) && cache.contains(3));
}

static void testUpdateAndErase() {
    LRUCache<std::string, int> cache(3);
    cache.put("a", 1);
    cache.put("a", 10);
    assert(cache.size() == 1 && *cache.get("a") == 10);
    assert(cache.erase("a") && !cache.erase("a"));
    assert(cache.size() == 0);
}

static void testCallbackAndStats() {
    LRUCache<int, int> cache(2);
    std::vector<int> evicted;
    cache.onEvict([&](const int& k, const int&) { evicted.push_back(k); });
    for (int i = 0; i < 5; ++i) cache.put(i, i * i);
    assert((evicted == std::vector<int>{0, 1, 2}));

    cache.get(4);
    cache.get(0);
    assert(cache.hits() == 1 && cache.misses() == 1);
    assert(!cache.getCopy(100).has_value());
}

static void testGetOrCompute() {
    LRUCache<int, long long> memo(100);
    int calls = 0;
    auto slowSquare = [&](int x) { ++calls; return static_cast<long long>(x) * x; };
    assert(memo.getOrCompute(12, slowSquare) == 144);
    assert(memo.getOrCompute(12, slowSquare) == 144);
    assert(calls == 1);
}

static void testIterationOrder() {
    LRUCache<int, int> cache(3);
    cache.put(1, 1); cache.put(2, 2); cache.put(3, 3);
    cache.get(1);
    std::vector<int> order;
    for (const auto& [k, v] : cache) order.push_back(k);
    assert((order == std::vector<int>{1, 3, 2}));
}

int main() {
    testEvictionOrder();
    testUpdateAndErase();
    testCallbackAndStats();
    testGetOrCompute();
    testIterationOrder();
    std::cout << "All LRUCache tests passed\n";
    return 0;
}
