#pragma once

#include <cstddef>
#include <functional>
#include <list>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace ctr {

// Least-Recently-Used cache with O(1) get / put / erase.
//  - std::list keeps entries ordered from most to least recently used.
//  - std::unordered_map maps each key to its list node, so a hit can be moved
//    to the front with list::splice (no allocation, iterators stay valid).
template <typename Key, typename Value, typename Hash = std::hash<Key>>
class LRUCache {
public:
    using EvictionCallback = std::function<void(const Key&, const Value&)>;

    explicit LRUCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity_ == 0) throw std::invalid_argument("LRUCache capacity must be > 0");
    }

    void onEvict(EvictionCallback cb) { onEvict_ = std::move(cb); }

    // Returns a pointer to the cached value (nullptr on miss) and marks it as recently used.
    Value* get(const Key& key) {
        auto it = map_.find(key);
        if (it == map_.end()) { ++misses_; return nullptr; }
        ++hits_;
        items_.splice(items_.begin(), items_, it->second);
        return &it->second->second;
    }

    std::optional<Value> getCopy(const Key& key) {
        if (Value* v = get(key)) return *v;
        return std::nullopt;
    }

    template <typename V>
    void put(const Key& key, V&& value) {
        auto it = map_.find(key);
        if (it != map_.end()) {
            it->second->second = std::forward<V>(value);
            items_.splice(items_.begin(), items_, it->second);
            return;
        }
        if (items_.size() == capacity_) evictOldest();
        items_.emplace_front(key, std::forward<V>(value));
        map_.emplace(key, items_.begin());
    }

    // Returns the cached value or computes, stores and returns it.
    template <typename Factory>
    Value& getOrCompute(const Key& key, Factory&& compute) {
        if (Value* v = get(key)) return *v;
        put(key, compute(key));
        return items_.front().second;
    }

    bool erase(const Key& key) {
        auto it = map_.find(key);
        if (it == map_.end()) return false;
        items_.erase(it->second);
        map_.erase(it);
        return true;
    }

    bool contains(const Key& key) const { return map_.count(key) != 0; }
    std::size_t size()     const noexcept { return items_.size(); }
    std::size_t capacity() const noexcept { return capacity_; }
    std::size_t hits()     const noexcept { return hits_; }
    std::size_t misses()   const noexcept { return misses_; }

    // Iterates from most to least recently used.
    auto begin() const { return items_.cbegin(); }
    auto end()   const { return items_.cend(); }

private:
    using Entry = std::pair<Key, Value>;

    void evictOldest() {
        const Entry& oldest = items_.back();
        if (onEvict_) onEvict_(oldest.first, oldest.second);
        map_.erase(oldest.first);
        items_.pop_back();
    }

    std::size_t capacity_;
    std::list<Entry> items_;
    std::unordered_map<Key, typename std::list<Entry>::iterator, Hash> map_;
    EvictionCallback onEvict_;
    std::size_t hits_ = 0;
    std::size_t misses_ = 0;
};

} // namespace ctr
