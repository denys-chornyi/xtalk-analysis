//
//  data-structures.hpp
//  xtalk-calc
//
//  Created by Alexandre Truppel on 26/11/2021.
//  Copyright © 2021 Alexandre Truppel. All rights reserved.
//

#ifndef data_structures_hpp
#define data_structures_hpp

#include <initializer_list>
#include <type_traits>
#include <algorithm>
#include <optional>
#include <string>
#include <vector>
#include <stack>
#include <queue>
#include <cmath>

// TODO: which is faster? unordered versions seem marginally faster
#include <unordered_map>
#include <map>
template<typename T1, typename T2>
using my_map = std::unordered_map<T1, T2>;

#include <unordered_set>
#include <set>
template<typename T1>
using my_set = std::unordered_set<T1>;


template<typename T, typename priority_t>
struct my_priority_queue {
    using element_t = std::pair<priority_t, T>;
    std::priority_queue<element_t, std::vector<element_t>, std::greater<element_t>> elements {};
    
    // Items with smallest priority value get popped first
    
    inline bool empty() const {
        return elements.empty();
    }
    
    inline int size() const {
        return (int)elements.size();
    }
    
    inline void push(T item, priority_t priority) {
        elements.emplace(priority, item);
    }
    
    inline T top() {
        return elements.top().second;
    }
    
    inline T pop() {
        T bestItem = elements.top().second;
        elements.pop();
        return bestItem;
    }
    
    inline void clear() {
        while (!empty()) { pop(); }
    }
};


template<typename T>
struct counted_set {
private:
    my_map<T, int> m = {};
    
public:
    counted_set() {}
    
    inline void clear() {
        m.clear();
    }
    
    inline bool contains(const T& value) const {
        return m.find(value) != m.end();
    }
    
    inline int count(const T& value) const {
        auto it = m.find(value);
        if (it != m.end()) {
            return it->second;
        }
        return 0;
    }
    
    inline void increment(const T& value) {
        m[value]++;
    }
    
    inline void decrement(const T& value) {
        auto it = m.find(value);
        if (it != m.end()) {
            it->second--;
            if (it->second == 0) {
                m.erase(it);
            }
        }
    }
    
    inline const my_map<T, int>& map() const {
        return m;
    }
    
    inline int size() {
        return m.size();
    }
};


template<typename T>
struct fixed_size_set {
private:
    std::vector<bool> v = {};
    
public:
    fixed_size_set() {}
    fixed_size_set(size_t size) : v(size, false) {}
    
    inline void clear() {
        std::fill(v.begin(), v.end(), false);
    }
    
    inline bool contains(const T& value) const {
        return v[arrayIndex(value)];
    }
    
    inline void insert(const T& value) {
        v[arrayIndex(value)] = true;
    }
    
    inline void remove(const T& value) {
        v[arrayIndex(value)] = false;
    }
    
private:
    inline int arrayIndex(const T& value) const {
        if constexpr (std::is_same<T, int>::value) {
            return value;
        }
        else {
            return value.arrayIndex();
        }
    }
};

template<typename T, int size>
struct static_size_set {
private:
    std::array<bool, size> v = {};
    
public:
    static_size_set() { clear(); }
    
    inline void clear() {
        std::fill(v.begin(), v.end(), false);
    }
    
    inline bool contains(const T& value) const {
        return v[arrayIndex(value)];
    }
    
    inline void insert(const T& value) {
        v[arrayIndex(value)] = true;
    }
    
    inline void remove(const T& value) {
        v[arrayIndex(value)] = false;
    }
    
private:
    inline int arrayIndex(const T& value) const {
        if constexpr (std::is_same<T, int>::value) {
            return value;
        }
        else {
            return value.arrayIndex();
        }
    }
};

template<typename Key, typename Value>
struct fixed_size_map {
private:
    std::vector<std::optional<Value>> v = {};
    
public:
    fixed_size_map() {}
    fixed_size_map(size_t size) : v(size, std::nullopt) {}
    fixed_size_map(size_t size, Value defaultValue) : v(size, defaultValue) {}
    
    inline void clear() {
        std::fill(v.begin(), v.end(), std::nullopt);
    }
    
    inline bool contains(const Key& key) const {
        return v[arrayIndex(key)].has_value();
    }
    
    inline Value& get(const Key& key) {
        return v[arrayIndex(key)].value();
    }
    
    inline const Value& get(const Key& key) const {
        return v[arrayIndex(key)].value();
    }
    
    inline void set(const Key& key, const Value& value) {
        v[arrayIndex(key)] = value;
    }
    
    inline void remove(const Key& key) {
        v[arrayIndex(key)] = std::nullopt;
    }
    
private:
    inline int arrayIndex(const Key& key) const {
        if constexpr (std::is_same<Key, int>::value) {
            return key;
        }
        else {
            return key.arrayIndex();
        }
    }
};

template<typename Key, typename Value, int size>
struct static_size_map {
private:
    std::array<std::optional<Value>, size> v = {};
    
public:
    static_size_map() { clear(); }
    static_size_map(Value defaultValue) {
        std::fill(v.begin(), v.end(), defaultValue);
    }
    
    inline void clear() {
        std::fill(v.begin(), v.end(), std::nullopt);
    }
    
    inline bool contains(const Key& key) const {
        return v[arrayIndex(key)].has_value();
    }
    
    inline Value& get(const Key& key) {
        return v[arrayIndex(key)].value();
    }
    
    inline const Value& get(const Key& key) const {
        return v[arrayIndex(key)].value();
    }
    
    inline void set(const Key& key, const Value& value) {
        v[arrayIndex(key)] = value;
    }
    
    inline void remove(const Key& key) {
        v[arrayIndex(key)] = std::nullopt;
    }
    
private:
    inline int arrayIndex(const Key& key) const {
        if constexpr (std::is_same<Key, int>::value) {
            return key;
        }
        else {
            return key.arrayIndex();
        }
    }
};


template<typename T> void remove(std::vector<T>& base, T item) {
    base.erase(std::remove(base.begin(), base.end(), item), base.end());
}

template<typename T> bool contains(const std::set<T>& s, T value) {
    return std::find(s.begin(), s.end(), value) != s.end();
}

template<typename T> bool contains(const std::unordered_set<T>& s, T value) {
    return std::find(s.begin(), s.end(), value) != s.end();
}

#endif /* data_structures_hpp */
