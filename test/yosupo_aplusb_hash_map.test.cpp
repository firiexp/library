#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/container/hash_map.cpp"

struct GroupedKey {
    int id;
    explicit GroupedKey(int id) : id(id) {}
    bool operator==(const GroupedKey &other) const { return id == other.id; }
};

template<>
struct std::hash<GroupedKey> {
    size_t operator()(const GroupedKey &key) const { return key.id / 16; }
};

void check_wrapped_cluster() {
    HashMap<GroupedKey, int> table;
    table.reserve(8);
    int wrap = -1, at_zero = -1;
    uintptr_t zero_address = 0;
    for (int key = 0; key < 65536 && wrap == -1; key += 16) {
        auto first = uintptr_t(&table[GroupedKey(key)]);
        auto second = uintptr_t(&table[GroupedKey(key + 1)]);
        if (second < first) {
            wrap = key;
            zero_address = second;
        }
        table.clear();
    }
    assert(wrap != -1);
    for (int key = 0; key < 65536 && at_zero == -1; key += 16) {
        if (uintptr_t(&table[GroupedKey(key)]) == zero_address) at_zero = key;
        table.clear();
    }
    assert(at_zero != -1);

    vector<int> keys{wrap, at_zero, wrap + 1, wrap + 2, at_zero + 1, wrap + 3};
    map<int, int> expected;
    for (int key : keys) table[GroupedKey(key)] = expected[key] = key + 10;
    auto *stationary = table.find(GroupedKey(at_zero));
    for (int key : {wrap, wrap + 2, at_zero, wrap + 3, at_zero + 1, wrap + 1}) {
        bool removed = table.erase(GroupedKey(key));
        assert(removed);
        expected.erase(key);
        if (key == wrap) assert(table.find(GroupedKey(at_zero)) == stationary);
        assert(table.size() == expected.size());
        for (int k : keys) {
            auto p = table.find(GroupedKey(k));
            assert(table.contains(GroupedKey(k)) == bool(expected.count(k)));
            if (expected.count(k)) assert(p && *p == expected.at(k));
            else assert(!p);
        }
        removed = table.erase(GroupedKey(key));
        assert(!removed);
    }
}

void check_reserve() {
    HashMap<int, int> table;
    table.reserve(64);
    table[0] = 9;
    auto *first = table.find(0);
    for (int key = 1; key < 64; ++key) table[key] = key;
    table.reserve(0);
    table.reserve(64);
    table[0] = 10;
    assert(first == table.find(0) && *first == 10);
    assert(table.size() == 64);
    table.reserve(1000);
    for (int key = 0; key < 64; ++key) {
        auto p = table.find(key);
        assert(p && *p == (key == 0 ? 10 : key));
    }
    try {
        table.reserve(numeric_limits<size_t>::max());
        assert(false);
    } catch (const length_error &) {}
    assert(table.size() == 64 && *table.find(0) == 10);
}

void check_against_map() {
    HashMap<long long, int> table;
    const auto &view = table;
    static_assert(is_same_v<decltype(view.find(0)), const int *>);
    map<long long, int> expected;
    vector<long long> keys{LLONG_MIN, LLONG_MAX, 0, -1};
    for (int i = 1; i <= 2048; ++i) keys.push_back(i * (1LL << 40));
    for (long long k : keys) table[k] = expected[k] = int(expected.size());

    mt19937 rng(560);
    for (int i = 0; i < 50000; ++i) {
        long long key = keys[rng() % keys.size()];
        int value = int(rng() % 1000000);
        switch (rng() % 5) {
        case 0:
            table[key] = expected[key] = value;
            break;
        case 1: {
            auto &actual = table[key];
            assert(actual == expected[key]);
            actual += 1;
            ++expected[key];
            break;
        }
        case 2: {
            bool removed = table.erase(key);
            bool existed = expected.erase(key);
            assert(removed == existed);
            break;
        }
        default: {
            auto p = table.find(key);
            auto it = expected.find(key);
            assert((p != nullptr) == (it != expected.end()));
            if (p) {
                assert(*p == it->second);
                *p = it->second = value;
            }
        }
        }
        if (i % 997 == 0) {
            for (auto k : keys) {
                auto p = view.find(k);
                assert(view.contains(k) == bool(expected.count(k)));
                if (expected.count(k)) assert(p && *p == expected.at(k));
                else assert(!p);
            }
        }
        if (i % 2347 == 0) table.reserve(rng() % 3000);
        if (i % 10000 == 9999) {
            table.clear();
            expected.clear();
        }
        assert(table.size() == expected.size());
    }
}

struct Value {
    inline static int live = 0;
    int payload = 42;
    Value() { ++live; }
    Value(Value &&other) noexcept : payload(other.payload) { ++live; }
    ~Value() { --live; }
};

void check_value_lifetime() {
    HashMap<string, Value> table;
    for (int i = 0; i < 100; ++i) {
        auto &v = table[to_string(i)];
        assert(v.payload == 42);
        v.payload = i;
    }
    table.reserve(1000);
    auto moved = std::move(table);
    assert(table.size() == 0);
    table["new"].payload = -1;
    assert(Value::live == 101);
    for (int i = 0; i < 100; ++i) {
        auto p = moved.find(to_string(i));
        assert(p && p->payload == i);
    }
    bool removed = moved.erase("52");
    assert(removed && Value::live == 100);
    table = std::move(moved);
    assert(Value::live == 99 && table.size() == 99);
    table.clear();
    assert(Value::live == 0);
}

int main() {
    check_wrapped_cluster();
    check_reserve();
    check_against_map();
    check_value_lifetime();
}
