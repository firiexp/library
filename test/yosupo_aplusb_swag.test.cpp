#define STANDALONE

#include <cassert>
#include <deque>
#include <limits>
#include <optional>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
using namespace std;

#include "../datastructure/static_range/swag.cpp"
#include "../datastructure/static_range/swag_deque.cpp"

struct Affine {
    using T = pair<long long, long long>;
    static T f(T a, T b) {
        return {a.first * b.first % 998244353,
                (a.second * b.first + b.second) % 998244353};
    }
    static T e() { return {1, 0}; }
};

struct Concat {
    using T = string;
    static T f(const T &a, const T &b) { return a + b; }
    static T e() { return ""; }
};

struct CopyOnly {
    string value;
    explicit CopyOnly(string s) : value(s) {}
    CopyOnly(const CopyOnly &) = default;
    CopyOnly(CopyOnly &&) = delete;
    CopyOnly &operator=(CopyOnly &&) = delete;
    CopyOnly &operator=(const CopyOnly &) = delete;
    bool operator==(const CopyOnly &other) const { return value == other.value; }
};

struct CopyOnlyConcat {
    using T = CopyOnly;
    static T f(const T &a, const T &b) { return T(a.value + b.value); }
    static T e() { return T(""); }
};

template<class G, class Generator>
void check(Generator generate) {
    mt19937 rng(122);
    for (int tc = 0; tc < 1000; ++tc) {
        SWAG<G> q;
        deque<typename G::T> values;
        auto verify = [&]() {
            const auto &view = q;
            assert(view.size() == values.size());
            assert(view.empty() == values.empty());
            auto expected = G::e();
            for (const auto &v : values) expected = G::f(expected, v);
            assert(q.fold() == expected);
        };
        verify();
        q.push(G::e());
        values.push_back(G::e());
        verify();
        assert(!q.empty() && q.fold() == G::e());
        for (int i = 0; i < 1000; ++i) {
            if (values.empty() || rng() % 2 == 0) {
                auto v = generate(rng);
                q.push(v);
                values.push_back(v);
            } else {
                q.pop();
                values.pop_front();
            }
            verify();
        }
        while (!values.empty()) {
            q.pop();
            values.pop_front();
            verify();
        }
        auto v = generate(rng);
        q.push(v);
        values.push_back(v);
        verify();
        q.pop();
        values.pop_front();
        verify();
        assert(q.fold() == G::e());
    }
}

template<class G, class Generator>
void check_deque(Generator generate) {
    mt19937 rng(330);
    TwoStackDeque<G> q;
    deque<typename G::T> values;
    auto verify = [&]() {
        const auto &view = q;
        assert(view.size() == values.size());
        assert(view.empty() == values.empty());
        auto expected = G::e();
        for (const auto &v : values) expected = G::f(expected, v);
        assert(q.fold() == expected);
    };
    verify();
    for (int tc = 0; tc < 100; ++tc) {
        q.push_back(G::e());
        values.push_back(G::e());
        verify();
        assert(!q.empty() && q.fold() == G::e());
        for (int i = 0; i < 1000; ++i) {
            int op = i < 64 ? tc % 2 : i < 128 ? 3 - tc % 2 : rng() % 4;
            if (op == 0) {
                auto v = generate(rng);
                q.push_front(v);
                values.push_front(v);
            } else if (op == 1) {
                auto v = generate(rng);
                q.push_back(v);
                values.push_back(v);
            } else if (op == 2) {
                q.pop_front();
                if (!values.empty()) values.pop_front();
            } else {
                q.pop_back();
                if (!values.empty()) values.pop_back();
            }
            verify();
        }
        while (!values.empty()) {
            if (rng() % 2) q.pop_front(), values.pop_front();
            else q.pop_back(), values.pop_back();
            verify();
        }
        q.pop_front();
        q.pop_back();
        verify();
    }
}

template<class V>
struct Maximum {
    using T = V;
    static T f(T a, T b) { return a < b ? b : a; }
    static T e() { return numeric_limits<T>::lowest(); }
};

template<class T>
void check_extremes() {
    T lo = numeric_limits<T>::lowest(), hi = numeric_limits<T>::max();
    SWAG<Maximum<T>> q;
    assert(q.fold() == lo);
    for (int i = 0; i < 1024; ++i) q.push(lo);
    q.push(hi);
    for (int i = 0; i <= 1024; ++i) {
        assert(q.fold() == hi);
        q.pop();
        q.push(lo);
    }
    assert(q.fold() == lo);
    while (!q.empty()) q.pop();
    assert(q.fold() == lo);

    for (int n : {0, 1, 2, 3, 4, 31, 32, 33, 1023, 1024}) {
        TwoStackDeque<Maximum<T>> deq;
        deq.pop_front();
        deq.pop_back();
        for (int i = 0; i < n; ++i) deq.push_back(lo);
        deq.push_back(hi);
        while (!deq.empty()) {
            assert(deq.fold() == hi);
            deq.pop_front();
        }
        assert(deq.fold() == lo);
        for (int i = 0; i < n; ++i) deq.push_front(hi);
        deq.push_front(lo);
        for (int i = 0; i < n; ++i) {
            assert(deq.fold() == hi);
            deq.pop_back();
        }
        assert(deq.fold() == lo);
        deq.pop_back();
        assert(deq.empty());
    }
}

struct Counted : Affine {
    inline static int operations;
    static T f(T a, T b) {
        ++operations;
        return Affine::f(a, b);
    }
};

void check_queue() {
    for (int n = 1; n <= 64; ++n) {
        SWAG<Counted> q;
        Counted::operations = 0;
        for (int i = 0; i < n; ++i) q.push({2, i});
        while (!q.empty()) q.pop();
        assert(Counted::operations == (n == 1 ? 0 : 2 * n - 3));
    }
    SWAG<Counted> q;
    q.push({2, 1});
    q.push({3, 2});
    q.push({4, 3});
    q.pop();
    q.push({5, 4});
    Counted::operations = 0;
    for (int i = 0; i < 100; ++i) assert(q.fold() == Affine::T(60, 59));
    assert(Counted::operations == 1);
    auto copy = q;
    q.pop();
    assert(q.fold() == Affine::T(20, 19));
    copy.push({1, 5});
    assert(copy.fold() == Affine::T(60, 64));
    auto moved = std::move(q);
    assert(moved.fold() == Affine::T(20, 19));
    assert(q.empty() && q.size() == 0 && q.fold() == Counted::e());
    q.push({7, 3});
    assert(q.fold() == Affine::T(7, 3));
}

struct Label {
    string value;
    explicit Label(string s) : value(std::move(s)) {}
};

struct Join {
    using T = Label;
    static T f(const T& a, const T& b) { return T(a.value + b.value); }
    static T e() { return T(""); }
};

void check_redistribution() {
    for (int n = 1; n <= 64; ++n) {
        TwoStackDeque<Join> q;
        string s;
        for (int i = 0; i < n; ++i) {
            string c(1, 'a' + i % 26);
            s += c;
            q.push_back(Label(c));
        }
        auto copy = q;
        q.pop_front();
        assert(q.fold().value == s.substr(1));
        assert(copy.fold().value == s);
        q.push_front(Label("!"));
        assert(q.fold().value == "!" + s.substr(1));
        for (int i = 0; i < n; ++i) q.pop_back();
        assert(q.empty());
        for (int i = 0; i < n; ++i) q.push_front(Label(string(1, s[i])));
        q.pop_back();
        assert(q.fold().value == string(s.rbegin(), s.rend() - 1));
    }
}

int main() {
    check_redistribution();
    check_extremes<bool>();
    check_extremes<signed char>();
    check_extremes<unsigned char>();
    check_extremes<short>();
    check_extremes<unsigned short>();
    check_extremes<int>();
    check_extremes<unsigned>();
    check_extremes<long long>();
    check_extremes<unsigned long long>();
    check_queue();
    check<Affine>([](mt19937 &rng) { return Affine::T{rng() % 17, rng() % 19}; });
    check<Concat>([](mt19937 &rng) { return string(1, 'a' + rng() % 26); });
    check_deque<Affine>([](mt19937 &rng) { return Affine::T{rng() % 17, rng() % 19}; });
    check_deque<Concat>([](mt19937 &rng) { return string(1, 'a' + rng() % 26); });
    SWAG<CopyOnlyConcat> q;
    q.push(CopyOnly("a"));
    q.push(CopyOnly("b"));
    q.pop();
    q.push(CopyOnly("c"));
    assert(q.fold().value == "bc");
    q.pop();
    q.pop();
    assert(q.fold().value.empty());
    q.push(CopyOnly("d"));
    assert(q.fold().value == "d");
    q.push(CopyOnly("e"));
    q.push(CopyOnly("f"));
    q.pop();
    assert(q.fold().value == "ef");
    q.push(CopyOnly("g"));
    assert(q.fold().value == "efg");
    q.pop();
    q.pop();
    q.pop();
    assert(q.empty());
}
