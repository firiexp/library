#define STANDALONE

#include <algorithm>
#include <cassert>
#include <climits>
#include <limits>
#include <random>
#include <tuple>
#include <vector>
using namespace std;

using ll = long long;

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

#include <charconv>
#include "../util/basic/fastio.cpp"
#include "../graph/directed/functional_graph.cpp"

tuple<vector<int>, int, int> walk_info(const vector<int> &to, int start) {
    int n = to.size();
    vector<int> pos(n, -1), ord;
    int cur = start;
    while (pos[cur] == -1) {
        pos[cur] = ord.size();
        ord.push_back(cur);
        cur = to[cur];
    }
    return {ord, pos[cur], (int)ord.size() - pos[cur]};
}

int brute_jump(const vector<int> &to, int start, long long k) {
    auto [ord, offset, len] = walk_info(to, start);
    if (k < (int)ord.size()) return ord[k];
    return ord[offset + (k - offset) % len];
}

void check_index(const FunctionalGraph &fg) {
    for (int v = 0; v < fg.n; ++v) {
        int d = fg.steps_to_cycle(v), id = fg.cycle_id(v);
        assert(fg.jump(v, d) == fg.cycle_vertex(v));
        assert(fg.cycle(id)[fg.cycle_index(v)] == fg.cycle_vertex(v));
        if (d) assert(fg.steps_to_cycle(fg.to[v]) == d - 1);
    }
}

int brute_meeting_time(const vector<int> &to, int u, int v) {
    for (int t = 0; t < (int)to.size(); ++t) {
        if (u == v) return t;
        u = to[u];
        v = to[v];
    }
    return -1;
}

void check_queries(const FunctionalGraph &fg, const vector<int> &to) {
    check_index(fg);
    int n = to.size();
    for (int s = 0; s < n; ++s) {
        vector<int> expected(n, -1);
        int cur = s, d = 0;
        while (expected[cur] == -1) {
            expected[cur] = d++;
            cur = to[cur];
        }
        for (int t = 0; t < n; ++t) {
            assert(fg.distance(s, t) == expected[t]);
            int meeting = fg.meeting_time(s, t);
            assert(meeting == brute_meeting_time(to, s, t));
            if (meeting != -1) {
                assert(fg.jump(s, meeting) == fg.jump(t, meeting));
                if (meeting > 0) assert(fg.jump(s, meeting - 1) != fg.jump(t, meeting - 1));
            }
        }
    }
}

void exhaustive_query_check() {
    for (int n = 1; n <= 6; ++n) {
        int total = 1;
        for (int i = 0; i < n; ++i) total *= n;
        for (int mask = 0; mask < total; ++mask) {
            vector<int> to(n);
            int cur = mask;
            for (int &v : to) {
                v = cur % n;
                cur /= n;
            }
            check_queries(FunctionalGraph(to), to);
        }
    }
}

void self_check() {
    FunctionalGraph fixed(vector<int>{1, 2, 0, 0, 3, 3, 1, 7, 0});
    check_queries(fixed, fixed.to);
    assert(fixed.meeting_time(0, 1) == -1);
    assert(fixed.meeting_time(4, 5) == 1);
    assert(fixed.meeting_time(3, 8) == 1);
    assert(fixed.meeting_time(3, 6) == -1);
    assert(fixed.meeting_time(4, 1) == 2);
    assert(fixed.meeting_time(0, 7) == -1);
    assert(fixed.meeting_time(7, 7) == 0);
    mt19937 rng(0);
    for (int tc = 0; tc < 500; ++tc) {
        int n = rng() % 30 + 1;
        vector<int> to(n);
        for (int v = 0; v < n; ++v) to[v] = rng() % n;

        FunctionalGraph fg(n);
        for (int v = 0; v < n; ++v) fg.set_edge(v, to[v]);
        fg.build();

        FunctionalGraph fg2(to);
        check_queries(fg, to);
        for (int v = 0; v < n; ++v) {
            assert(fg.jump(v, 0) == v);
            assert(fg.jump(v, 1) == to[v]);
            assert(fg.jump(v, 37) == fg2.jump(v, 37));

            auto [ord, offset, len] = walk_info(to, v);
            int entry = ord[offset];
            assert(fg.steps_to_cycle(v) == offset);
            assert(fg.cycle_vertex(v) == entry);
            assert(fg.cycle_size(v) == len);
            assert(fg.in_cycle(v) == (offset == 0));
            assert(fg.cycle_id(v) == fg.cycle_id(entry));

            const auto &cyc = fg.cycle(fg.cycle_id(v));
            assert((int)cyc.size() == len);
            assert(cyc[fg.cycle_index(v)] == entry);

            for (long long k : {0LL, (long long)offset, (long long)offset + len,
                                LLONG_MAX - 1, LLONG_MAX}) {
                assert(fg.jump(v, k) == brute_jump(to, v, k));
            }

            for (long long k = 0; k <= 100; ++k) {
                assert(fg.jump(v, k) == brute_jump(to, v, k));
            }
            for (int rep = 0; rep < 20; ++rep) {
                long long k = (long long)(rng() % 1000000) * (rng() % 1000000);
                assert(fg.jump(v, k) == brute_jump(to, v, k));
            }
        }

        vector<int> seen_cycle(fg.cycles.size());
        for (int cid = 0; cid < (int)fg.cycles.size(); ++cid) {
            const auto &cyc = fg.cycle(cid);
            for (int i = 0; i < (int)cyc.size(); ++i) {
                int v = cyc[i];
                assert(fg.in_cycle(v));
                assert(to[v] == cyc[(i + 1) % cyc.size()]);
                ++seen_cycle[cid];
            }
        }
        for (int cid = 0; cid < (int)fg.cycles.size(); ++cid) {
            assert(seen_cycle[cid] == (int)fg.cycle(cid).size());
        }

        for (int v = 0; v < n; ++v) {
            to[v] = rng() % n;
            fg.set_edge(v, to[v]);
        }
        fg.build();
        FunctionalGraph rebuilt(to);
        check_queries(fg, to);
        assert(fg.cycles == rebuilt.cycles);
        for (int v = 0; v < n; ++v) {
            assert(fg.cycle_id(v) == rebuilt.cycle_id(v));
            assert(fg.cycle_index(v) == rebuilt.cycle_index(v));
            assert(fg.cycle_size(v) == rebuilt.cycle_size(v));
            assert(fg.steps_to_cycle(v) == rebuilt.steps_to_cycle(v));
            assert(fg.cycle_vertex(v) == rebuilt.cycle_vertex(v));
            assert(fg.jump(v, LLONG_MAX) == brute_jump(to, v, LLONG_MAX));
        }
    }

    FunctionalGraph empty(vector<int>{});
    empty.build();
    assert(empty.cycles.empty());
    check_index(empty);
    for (int n : {1, 2, 3, 7, 8, 9, 1023, 1024, 1025, 200000}) {
        vector<int> to(n);
        for (int v = 0; v < n; ++v) to[v] = min(v + 1, n - 1);
        FunctionalGraph fg(to);
        for (int v = 0; v < n; ++v) {
            assert(fg.distance(v, n - 1) == n - 1 - v);
            assert(fg.meeting_time(v, n - 1) == n - 1 - v);
            assert(fg.meeting_time(v, 0) == (v == 0 ? 0 : n - 1));
            assert(fg.distance(v, v) == 0);
            assert(fg.distance(v, 0) == (v == 0 ? 0 : -1));
            int t = n / 2;
            assert(fg.distance(v, t) == (v <= t ? t - v : -1));
        }
        check_index(fg);
        for (int v : {0, n / 2, n - 1}) {
            for (long long k : {0LL, 1LL, (long long)n - v - 1,
                                (long long)n - v, LLONG_MAX}) {
                int expected = k >= n - v - 1 ? n - 1 : v + (int)k;
                assert(fg.jump(v, k) == expected);
            }
            for (int k = 1; k < n - v - 1; k *= 2) {
                assert(fg.jump(v, k) == v + k);
            }
        }
        fg.set_edge(n - 1, 0);
        fg.build();
        check_index(fg);
        for (int v = 0; v < n; ++v) {
            assert(fg.distance(v, n / 2) == (n / 2 - v + n) % n);
            assert(fg.meeting_time(v, n / 2) == (v == n / 2 ? 0 : -1));
        }
        for (int v : {0, n / 2, n - 1}) {
            assert(fg.in_cycle(v));
            for (long long k : {0LL, 1LL, (long long)n, LLONG_MAX}) {
                assert(fg.jump(v, k) == (v + k % n) % n);
            }
        }
        for (int shape = 0; shape < 3; ++shape) {
            for (int v = 0; v < n; ++v) {
                fg.set_edge(v, shape == 0 ? v : shape == 1 ? 0 : max(v - 1, 0));
            }
            fg.build();
            check_index(fg);
            for (int v = 0; v < n; ++v) {
                assert(fg.jump(v, 0) == v);
                assert(fg.jump(v, LLONG_MAX) == (shape == 0 ? v : 0));
                int distance = shape == 0 ? (v == 0 ? 0 : -1) : shape == 1 ? (v != 0) : v;
                assert(fg.distance(v, 0) == distance);
                assert(fg.meeting_time(v, 0) == distance);
                if (shape == 2 && v > 1) {
                    assert(fg.jump(v, v - 1) == 1);
                    assert(fg.distance(v, 1) == v - 1);
                }
            }
        }
    }
}

void deep_meeting_check() {
    int depth = 100000;
    vector<int> to(2 * depth + 1);
    for (int v = 1; v <= depth; ++v) {
        to[v] = v - 1;
        to[depth + v] = v == 1 ? 0 : depth + v - 1;
    }
    FunctionalGraph fg(to);
    for (int v = 1; v <= depth; ++v) assert(fg.meeting_time(v, depth + v) == v);
    fg.set_edge(depth + depth / 2, depth / 2 - 1);
    fg.build();
    for (int v = depth / 2; v <= depth; ++v) {
        assert(fg.meeting_time(v, depth + v) == v - depth / 2 + 1);
    }
}

void check_long_branches() {
    mt19937 rng(1952);
    for (int depth : {15, 16, 17, 31, 32, 33, 63, 64, 65, 257, 1025}) {
        int n = depth * 3;
        vector<int> perm(n), to(n);
        for (int i = 0; i < n; ++i) perm[i] = i;
        shuffle(perm.begin(), perm.end(), rng);
        for (int i = 0; i < depth; ++i) {
            to[perm[i]] = perm[i == 0 ? 2 : i - 1];
            to[perm[i + depth]] = perm[i == 0 ? 2 : i - 1 + depth];
            to[perm[i + 2 * depth]] = perm[rng() % (i + 2 * depth)];
        }
        FunctionalGraph fg(to);
        check_index(fg);
        for (int i = 0; i < 1200; ++i) {
            int u = rng() % n, v = rng() % n;
            auto [walk, offset, len] = walk_info(to, u);
            int k = rng() % n;
            int target = k < (int)walk.size() ? walk[k] : walk[offset + (k - offset) % len];
            assert(fg.jump(u, k) == target);
            auto it = find(walk.begin(), walk.end(), v);
            int distance = it == walk.end() ? -1 : int(it - walk.begin());
            assert(fg.distance(u, v) == distance);
            assert(fg.meeting_time(u, v) == brute_meeting_time(to, u, v));
        }
        for (int i = 1; i < depth; ++i)
            assert(fg.meeting_time(perm[i], perm[i + depth]) == i + 1);
    }
}

void parallel_paths_check() {
    int width = 128, depth = 1057;
    vector<int> to(width * (depth + 1));
    for (int v = 0; v < (int)to.size(); ++v) to[v] = v < width ? 0 : v - width;
    FunctionalGraph fg(to);
    for (int k : {1, 15, 16, 31, 32, 33, 63, 64, 65, 1023, 1024, 1025}) {
        for (int v = width * depth; v < (int)to.size(); ++v) {
            int u = v - k * width;
            assert(fg.jump(v, k) == u);
            assert(fg.distance(v, u) == k);
            assert(fg.distance(v, u ^ 1) == -1);
            assert(fg.meeting_time(v, v ^ 1) == depth + 1);
        }
    }
}

int main() {
    self_check();
    exhaustive_query_check();
    deep_meeting_check();
    check_long_branches();
    parallel_paths_check();
}
