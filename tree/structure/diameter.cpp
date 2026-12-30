#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_CPP

namespace tree_diameter_detail {
inline int target(int e) { return e; }
inline int cost(int) { return 1; }

template<class T>
inline int target(const pair<int, T> &e) { return e.first; }

template<class T>
inline const T &cost(const pair<int, T> &e) { return e.second; }

template<class T, class Edge>
inline pair<T, pair<int, int>> endpoints(const vector<vector<Edge>> &g, vector<int> *path) {
    if (g.empty()) return {T(), {-1, -1}};
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    if (g.size() == 1) {
        if (path) path->push_back(0);
        return {T(), {0, 0}};
    }
    struct Branch {
        int v, parent, left, end, joint, return_end;
        int pending = -1, pending_parent = -1;
        T depth, best{}, return_dist{}, pending_dist{};

        Branch(int v, int parent, int left, const T &depth)
            : v(v), parent(parent), left(left), end(v), joint(v), return_end(v), depth(depth) {}
    };
    int n = int(g.size()), a = -1, b = -1;
    auto add = [](T &x, const T &y) {
        const T z(x + y);
        x = z;
    };
    T length{};
    int root = 0;
    for (; root < n; ++root) {
        assert(!g[root].empty());
        if (g[root].size() > 2) break;
        if (g[root].size() == 1) {
            a = b;
            b = root;
        }
    }
    if (root == n) {
        assert(a >= 0 && b >= 0);
        vector<int> neighbor_xor(path ? n : 0);
        for (int i = 0; i < n; ++i) {
#if defined(__GNUC__) || defined(__clang__)
            if (i < n - 32) __builtin_prefetch(g[i + 32].data());
#endif
            int adjacent = 0;
            for (const auto &e : g[i]) {
                int v = target(e);
                assert(0 <= v && v < n && v != i && !(cost(e) < T()));
                adjacent ^= v;
                add(length, v > i ? cost(e) : T());
            }
            if (path) neighbor_xor[i] = adjacent;
        }
        if (path) {
            path->resize(n);
            int u = a, v = b, p = 0, q = 0;
            for (int i = 0, j = n - 1; i <= j; ++i, --j) {
                (*path)[i] = u;
                (*path)[j] = v;
                p = std::exchange(u, neighbor_xor[u] ^ p);
                q = std::exchange(v, neighbor_xor[v] ^ q);
            }
        }
        return {length, {a, b}};
    }
    int joint = root;
    a = b = root;
    Branch cur{root, -1, int(g[root].size()), T()};
    auto extend = [&](int x, const T &dist) {
        T reach = T(cur.depth + dist);
        if (cur.return_dist < reach) {
            cur.return_dist = reach;
            cur.return_end = x;
        }
        T candidate = T(cur.best + dist);
        if (length < candidate) {
            length = candidate;
            a = cur.end;
            b = x;
            joint = cur.joint;
        }
        if (cur.best < dist) {
            cur.best = dist;
            cur.joint = cur.v;
            cur.end = x;
        }
    };
    if (int(g[root].size()) == n - 1) {
        for (const auto &e : g[root]) {
            int v = target(e);
            assert(0 <= v && v < n && v != root && !(cost(e) < T()));
            extend(v, cost(e));
        }
        if (path) {
            if (a != root) path->push_back(a);
            path->push_back(root);
            if (b != root) path->push_back(b);
        }
        return {length, {a, b}};
    }
    vector<int> link(path ? n : 0);
    if (path) for (int i = 0; i < n; ++i) link[i] = int(g[i].size());
    const Edge *next = g[root].data();
    vector<Branch> branches;
    branches.reserve(min(n / 4, 64));
    for (;;) {
        int x;
        T dist{};
        if (!cur.left) {
            if (cur.pending >= 0) {
                cur.v = cur.pending;
                cur.parent = cur.pending_parent;
                next = g[cur.v].data();
                cur.left = int(g[cur.v].size());
                cur.pending = -1;
                add(cur.depth, cur.pending_dist);
                add(cur.best, cur.pending_dist);
                continue;
            }
            if (branches.empty()) break;
            x = cur.return_end;
            dist = cur.return_dist;
            cur = branches.back();
            branches.pop_back();
            next = g[cur.v].data();
        } else {
#if defined(__GNUC__) || defined(__clang__)
            if (cur.left > (path ? 1 : 24)) {
                int distance = cur.left > 24 ? 24 : 1;
                int y = target(next[cur.left - 1 - distance]);
                assert(0 <= y && y < n);
                __builtin_prefetch(g.data() + y);
            }
#endif
            const Edge *e = next + --cur.left;
            if (target(*e) == cur.parent) continue;
            int prev = cur.v, count;
            for (;;) {
                x = target(*e);
                assert(0 <= x && x < n && x != prev && !(cost(*e) < T()));
                add(dist, cost(*e));
                count = path ? std::exchange(link[x], prev) : int(g[x].size());
                if (count != 2) break;
                e = &g[x][target(g[x][0]) == prev];
                prev = x;
            }
            if (count > 1) {
#if defined(__GNUC__) || defined(__clang__)
                __builtin_prefetch(g[x].data());
#endif
                int v = std::exchange(cur.pending, x);
                int parent = std::exchange(cur.pending_parent, prev);
                T d = cur.pending_dist;
                cur.pending_dist = dist;
                if (v >= 0) {
                    if (branches.size() == unsigned(n) / 16) branches.reserve(n / 4);
                    branches.push_back(cur);
                    next = g[v].data();
                    cur = {v, parent, int(g[v].size()), d};
                }
                continue;
            }
        }
        extend(x, dist);
    }
    if (path) {
        vector<Branch>().swap(branches);
        for (int i = a; i != joint; i = link[i]) path->push_back(i);
        path->push_back(joint);
        size_t mid = path->size();
        for (int i = b; i != joint; i = link[i]) path->push_back(i);
        reverse(path->begin() + mid, path->end());
    }
    return {length, {a, b}};
}

template<class T, class Edge>
inline pair<T, vector<int>> path(const vector<vector<Edge>> &g) {
    vector<int> vertices;
    auto ends = endpoints<T>(g, &vertices);
    return {ends.first, std::move(vertices)};
}
}

inline pair<int, pair<int, int>> tree_diameter(const vector<vector<int>> &g) {
    return tree_diameter_detail::endpoints<int>(g, nullptr);
}

template<class T>
inline pair<T, pair<int, int>> tree_diameter(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter_detail::endpoints<T>(g, nullptr);
}

inline int diameter(const vector<vector<int>> &g) {
    return tree_diameter(g).first;
}

template<class T>
inline T diameter(const vector<vector<pair<int, T>>> &g) {
    const auto ends = tree_diameter(g);
    return ends.first;
}

inline pair<int, vector<int>> tree_diameter_path(const vector<vector<int>> &g) {
    return tree_diameter_detail::path<int>(g);
}

template<class T>
inline pair<T, vector<int>> tree_diameter_path(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter_detail::path<T>(g);
}

#endif

/**
 * @brief 木の直径(Tree Diameter)
 */
