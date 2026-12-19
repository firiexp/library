#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../util/basic/fastio.cpp"
#include "../datastructure/container/persistent_queue.cpp"

void check_access(const PersistentQueue<int> &q, int version, const deque<int> &expected) {
    assert(q.size(version) == (int)expected.size());
    assert(q.empty(version) == expected.empty());
    if (expected.empty()) return;
    assert(q.front(version) == expected.front());
    assert(q.back(version) == expected.back());
    for (int k = 0; k < (int)expected.size(); ++k) assert(q.get(version, k) == expected[k]);
}

void check_sliding_branches() {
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
            assert(q.front(q.push(branch, 42)) == 42);
            assert(q.size(original) == min(last + 1, width));
            assert(q.front(original) == max(0, last + 1 - width));
        }
    }
}

void self_check() {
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
    assert(q.front(q.push(version, -1)) == -1);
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
    assert(copy.front(copy.pop(b)) == "b");
    assert(strings.front(b) == "a");
}

void check_shared_rows() {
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

int main() {
    check_shared_rows();
    self_check();
    check_sliding_branches();
}
