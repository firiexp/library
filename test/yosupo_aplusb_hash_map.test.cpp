#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../datastructure/container/hash_map.cpp"

struct GroupedKey {
    inline static int copies = 0, moves = 0;
    int id;
    explicit GroupedKey(int id) : id(id) {}
    GroupedKey(const GroupedKey &other) : id(other.id) { ++copies; }
    GroupedKey(GroupedKey &&other) noexcept : id(exchange(other.id, -1)) { ++moves; }
    bool operator==(const GroupedKey &other) const { return id == other.id; }
};

template<>
struct std::hash<GroupedKey> {
    size_t operator()(const GroupedKey &key) const { return key.id / 128; }
};

inline void check_key_ownership() {
    HashMap<GroupedKey, int> table;
    const GroupedKey first(1);
    GroupedKey second(2);
    GroupedKey::copies = GroupedKey::moves = 0;
    table[first] = 10;
    assert(GroupedKey::copies == 1 && GroupedKey::moves == 0);
    table[std::move(second)] = 20;
    assert(GroupedKey::copies == 1 && GroupedKey::moves == 1 && second.id == -1);
    table[GroupedKey(3)] = 30;
    table[GroupedKey(4)] = 40;

    GroupedKey hit(1);
    GroupedKey::copies = GroupedKey::moves = 0;
    assert(table[first] == 10 && table[std::move(hit)] == 10);
    assert(hit.id == 1 && GroupedKey::copies == 0 && GroupedKey::moves == 0);
    const GroupedKey fifth(5);
    table[fifth] = 50;
    assert(GroupedKey::copies == 1);
    for (int i = 1; i <= 5; ++i) assert(table[GroupedKey(i)] == 10 * i);

    const string key(128, 'x');
    for (bool move_key : {false, true}) {
        HashMap<string, string> strings;
        for (const char *s : {"a", "b", "c", "d"}) strings[s] = key;
        if (move_key) strings[std::move(strings["a"])] = "inserted";
        else strings[strings["a"]] = "inserted";
        assert(strings.size() == 5 && *strings.find(key) == "inserted");
        if (!move_key) assert(strings["a"] == key);
    }
}

inline void check_traversal() {
    HashMap<int, int> table;
    const auto &view = table;
    auto check = [&](const vector<pair<int, int>> &expected) {
        vector<pair<int, int>> entries;
        view.for_each([&](auto &key, auto &value) {
            static_assert(is_same_v<decltype(key), const int &>);
            static_assert(is_same_v<decltype(value), const int &>);
            entries.emplace_back(key, value);
        });
        sort(entries.begin(), entries.end());
        assert(entries == expected && view.empty() == expected.empty());
    };
    check({});
    for (int i : {1, 2, 3}) table[i] = 10 * i;
    table.erase(2);
    table.reserve(128);
    table[4] = 40;
    table.for_each([](auto &key, auto &value) {
        static_assert(is_same_v<decltype(key), const int &>);
        static_assert(is_same_v<decltype(value), int &>);
        value += key;
    });
    check({{1, 11}, {3, 33}, {4, 44}});
    table.clear();
    check({});
}

inline void check_clusters() {
    mt19937 rng(788);
    for (int trial = 0; trial < 64; ++trial) {
        HashMap<GroupedKey, int> table;
        table.reserve(64);
        map<int, int> expected;
        vector<int> keys;
        for (int i = 0; i < 64; ++i) {
            int key = 128 * trial + i + (trial % 2 && i % 3 == 0 ? 128 : 0);
            keys.push_back(key);
            table[GroupedKey(key)] = expected[key] = key + 10;
        }
        auto copy = table;
        int *stationary = table.find(GroupedKey(keys[1]));
        shuffle(keys.begin() + 1, keys.end(), rng);
        for (int key : keys) {
            bool removed = table.erase(GroupedKey(key));
            assert(removed);
            if (key == keys.front()) assert(table.find(GroupedKey(128 * trial + 1)) == stationary);
            expected.erase(key);
            assert(table.size() == expected.size());
            for (int k : keys) {
                auto p = table.find(GroupedKey(k));
                assert(table.contains(GroupedKey(k)) == bool(expected.count(k)));
                if (expected.count(k)) assert(p && *p == expected.at(k));
                else assert(!p);
                assert(*copy.find(GroupedKey(k)) == k + 10);
            }
            removed = table.erase(GroupedKey(key));
            assert(!removed);
        }
    }
}

inline void check_alias_on_growth() {
    for (bool move_key : {false, true}) {
        HashMap<string, string> table;
        for (int i = 0; i < 2048; ++i) {
            string next = string(48, 'a') + to_string(i);
            auto &key = table["source"];
            key = next;
            if (move_key) table[std::move(key)] = "value";
            else table[key] = "value";
            if (!move_key) assert(*table.find("source") == next);
            assert(table.size() == size_t(i + 2) && *table.find(next) == "value");
        }
    }
}

inline void check_reserve() {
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
    for (auto n : {(size_t(1) << 31) + 1, numeric_limits<size_t>::max()}) {
        try {
            table.reserve(n);
            assert(false);
        } catch (const length_error &) {}
        assert(table.size() == 64 && *table.find(0) == 10);
    }
}

inline void check_against_map() {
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
    inline static bool fail = false;
    int payload = 42;
    Value() {
        if (fail) throw runtime_error("default");
        ++live;
    }
    Value(Value &&other) noexcept : payload(other.payload) { ++live; }
    ~Value() { --live; }
};

inline void check_value_lifetime() {
    HashMap<string, Value> table;
    for (int i = 0; i < 100; ++i) {
        Value::fail = true;
        try {
            table[to_string(i)];
            assert(false);
        } catch (const runtime_error &) {}
        Value::fail = false;
        assert(!table.contains(to_string(i)) && int(table.size()) == i && Value::live == i);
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

inline void check_zero_key() {
    HashMap<uint64_t, uint64_t> table;
    bool removed = table.erase(0);
    assert(!removed && !table.find(0));
    table[0] = UINT64_MAX;
    assert(table.size() == 1 && !table.empty());
    for (uint64_t i = 1; i <= 4; ++i) table[i] = i;
    table[table[0]] = 100;
    table.reserve(1000);
    auto copy = table;
    table.clear();
    assert(table.empty() && !table.contains(0));
    auto moved = std::move(copy);
    assert(copy.empty() && moved.size() == 6);
    moved.for_each([](const auto &k, auto &v) { v += k + 1; });
    map<uint64_t, uint64_t> expected{{0, 0}, {1, 3}, {2, 5}, {3, 7}, {4, 9}, {UINT64_MAX, 100}};
    as_const(moved).for_each([&](const auto &k, const auto &v) {
        assert(expected.at(k) == v);
        expected.erase(k);
    });
    assert(expected.empty());
    table = std::move(moved);
    removed = table.erase(0);
    assert(removed && !table.find(0) && table.size() == 5);
    uint64_t value = table[0];
    assert(value == 0 && table.size() == 6);

    int x = 1;
    HashMap<int, int *> ptr;
    ptr[0] = &x;
    ptr[-1] = &x;
    removed = ptr.erase(-1);
    assert(removed && *ptr.find(0) == &x);
    int *p = ptr[-1];
    assert(p == nullptr && ptr.contains(-1));
}

int main() {
    check_key_ownership();
    check_traversal();
    check_clusters();
    check_alias_on_growth();
    check_reserve();
    check_against_map();
    check_value_lifetime();
    check_zero_key();
}
