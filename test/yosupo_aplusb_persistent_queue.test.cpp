#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/container/persistent_queue.cpp"

inline void check_access(const PersistentQueue<int> &q, int version, const deque<int> &expected) {
    assert(q.size(version) == (int)expected.size());
    assert(q.empty(version) == expected.empty());
    if (expected.empty()) return;
    assert(q.front(version) == expected.front());
    assert(q.back(version) == expected.back());
    for (int k = 0; k < (int)expected.size(); ++k) assert(q.get(version, k) == expected[k]);
}

inline void check_sliding_branches() {
    for (int width : {1, 64, 1024}) {
        PersistentQueue<int> q;
        int version = 0;
        vector<pair<int, int>> snapshots;
        for (int i = 0; i < 30000; ++i) {
            version = q.push(version, i);
            if (q.size(version) > width) version = q.pop(version);
            assert(q.size(version) == min(i + 1, width));
            assert(q.front(version) == max(0, i + 1 - width));
            assert(q.back(version) == i);
            int k = i % q.size(version);
            assert(q.get(version, k) == max(0, i + 1 - width) + k);
            if (i % 997 == 0) snapshots.emplace_back(version, i);
        }
        for (auto [original, last] : snapshots) {
            deque<int> expected;
            for (int i = max(0, last + 1 - width); i <= last; ++i) expected.push_back(i);
            int branch = original;
            check_access(q, branch, expected);
            while (expected.size() > 1) {
                branch = q.pop(branch);
                expected.pop_front();
                assert(q.front(branch) == expected.front());
                assert(q.back(branch) == expected.back());
                assert(q.get(branch, int(expected.size()) / 2) == expected[expected.size() / 2]);
            }
            for (int i = 0; i < 2 * width + 65; ++i) {
                branch = q.push(branch, -i - 1);
                expected.push_back(-i - 1);
                assert(q.size(branch) == int(expected.size()));
                assert(q.front(branch) == expected.front());
                assert(q.back(branch) == expected.back());
                assert(q.get(branch, int(expected.size()) / 2) == expected[expected.size() / 2]);
            }
            check_access(q, branch, expected);
            while (!expected.empty()) {
                assert(q.front(branch) == expected.front());
                branch = q.pop(branch);
                expected.pop_front();
            }
            assert(q.empty(branch));
            int again = q.push(branch, 42);
            assert(q.front(again) == 42);
            assert(q.size(original) == min(last + 1, width));
            assert(q.front(original) == max(0, last + 1 - width));
        }
    }
}

inline void self_check() {
    mt19937 rng(103);
    for (int trial = 0; trial < 100; ++trial) {
        PersistentQueue<int> q;
        vector<deque<int>> states(1);
        assert(q.empty(0) && q.size(0) == 0);
        for (int step = 0; step < 1000; ++step) {
            int version = rng() % states.size();
            auto expected = states[version];
            int next;
            if (expected.empty() || rng() % 3) {
                int x = int(rng() % 101) - 50;
                next = q.push(version, x);
                expected.push_back(x);
            } else {
                assert(q.front(version) == expected.front());
                next = q.pop(version);
                expected.pop_front();
            }
            assert(next == (int)states.size());
            states.push_back(expected);
            for (int t : {version, next, int(rng() % states.size())}) {
                check_access(q, t, states[t]);
            }
        }
    }
    PersistentQueue<int> q;
    int version = 0;
    for (int i = 0; i < 65537; ++i) {
        version = q.push(version, i);
        assert(q.front(version) == 0);
        assert(q.back(version) == i);
        for (int k : {0, i / 2, i}) assert(q.get(version, k) == k);
    }
    for (int i = 0; i < 65536; ++i) {
        int branch = q.pop(version);
        assert(q.front(branch) == 1 && q.front(version) == 0);
        int tail = q.push(branch, -i);
        assert(q.size(tail) == q.size(version));
        assert(q.back(tail) == -i && q.get(tail, 0) == 1);
    }
    for (int i = 0; i < 65537; ++i) {
        assert(q.front(version) == i);
        version = q.pop(version);
    }
    assert(q.empty(version));
    int again = q.push(version, -1);
    assert(q.front(again) == -1);
    PersistentQueue<string> strings;
    int a = strings.push(0, "a"), b = strings.push(a, "b");
    assert(strings.front(b) == "a");
    auto copy = strings;
    const auto &view = strings;
    assert(view.get(b, 0) == "a" && view.get(b, 1) == "b" && view.back(b) == "b");
    string value = view.back(b);
    value[0] = 'z';
    int next = strings.push(b, "c");
    assert(next == b + 1 && view.back(b) == "b" && view.back(next) == "c");
    int popped = copy.pop(b);
    assert(copy.front(popped) == "b");
    assert(strings.front(b) == "a");
}

inline void check_shared_rows() {
    PersistentQueue<int> q;
    int version = 0;
    for (int i = 0; i < 255; ++i) version = q.push(version, i);
    vector<int> tails{version};
    for (int i = 1; i < 255; ++i) tails.push_back(q.pop(tails.back()));
    vector<int> branches;
    for (int i = 254; i >= 0; --i) branches.push_back(q.push(tails[i], -i));
    for (int i = 0; i < 255; ++i) {
        int branch = branches[254 - i];
        assert(q.size(branch) == 256 - i);
        assert(q.front(tails[i]) == i && q.back(tails[i]) == 254);
        for (int j = i; j < 255; ++j) assert(q.get(branch, j - i) == j);
        assert(q.back(branch) == -i);
    }
}

inline void check_nonconsecutive() {
    mt19937 rng(470);
    PersistentQueue<int> q;
    int version = 0;
    for (int i = 0; i <= 65538; ++i) {
        q.push(version, -i - 1);
        version = q.push(version, i);
        for (int k : {0, i, i / 2, int(rng() % (i + 1))}) assert(q.get(version, k) == k);
    }
}

inline void check_partial_blocks() {
    PersistentQueue<int> q;
    int tail = 0;
    for (int r = 1; r <= 272; ++r) {
        q.push(tail, -r);
        tail = q.push(tail, r - 1);
        if (r < 250) continue;
        vector<int> suffix{tail};
        for (int i = 1; i < r; ++i) suffix.push_back(q.pop(suffix.back()));
        auto before = q;
        for (int i = r - 1; i >= 0; --i) {
            int branch = q.push(suffix[i], -i);
            assert(q.size(branch) == r - i + 1 && q.back(branch) == -i);
            for (int j = i; j < r; ++j) assert(q.get(branch, j - i) == j);
            assert(q.front(suffix[i]) == i && before.back(suffix[i]) == r - 1);
        }
        int other = before.push(tail, -1);
        assert(before.front(other) == 0 && before.back(other) == -1);
    }
    for (int width : {2, 7, 8, 9, 63, 64, 65}) {
        int v = 0;
        deque<int> expected;
        for (int i = 0; i < 5000; ++i) {
            q.push(v, -i);
            v = q.push(v, i);
            expected.push_back(i);
            if (q.size(v) > width) {
                v = q.pop(v);
                expected.pop_front();
            }
            check_access(q, v, expected);
        }
    }
}

struct ThrowingItem {
    int value;

    explicit ThrowingItem(int x) : value(x) {}
    ThrowingItem(const ThrowingItem &) = default;
    ThrowingItem(ThrowingItem &&x) : value(x.value) {
        if (value < 0) throw runtime_error("move");
    }
};

inline void check_failed_push() {
    PersistentQueue<ThrowingItem> q;
    int v = 0;
    for (int i = 0; i <= 8192; ++i) {
        if (i % 4096 <= 1 || i % 4096 == 4095) {
            for (int attempt = 0; attempt < 2; ++attempt) {
                try {
                    q.push(v, ThrowingItem(-1));
                    assert(false);
                } catch (const runtime_error &) {}
                assert(q.size(v) == i);
                if (i) assert(q.back(v).value == i - 1);
            }
            auto copy = q;
            int u = copy.push(v, ThrowingItem(i));
            assert(copy.back(u).value == i);
        }
        v = q.push(v, ThrowingItem(i));
        assert(v == i + 1 && q.front(v).value == 0 && q.back(v).value == i);
    }
    for (int i = 0; i < q.size(v); ++i) assert(q.get(v, i).value == i);
}

int main() {
    check_failed_push();
    check_nonconsecutive();
    check_partial_blocks();
    check_shared_rows();
    self_check();
    check_sliding_branches();
}
