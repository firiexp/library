#ifndef FIRIEXP_LIBRARY_TREE_PATH_TREE_MO_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_TREE_MO_CPP

#include "../../util/offline/mo.cpp"

template<class Add, class Erase, class Output>
inline void tree_mo_solve(const vector<vector<int>> &g, const vector<pair<int, int>> &paths,
                          Add add, Erase erase, Output output, int root = 0) {
    if (paths.empty()) return;
    assert(g.size() <= ~0U / 4 + 1 && paths.size() <= ~0U / 2);
    int n = (int)g.size();
    assert(0 <= root && root < n);
    vector<MoQuery> queries;
    queries.reserve(paths.size());
    for (int i = 0; i < (int)paths.size(); ++i) {
        auto [u, v] = paths[i];
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u != v) queries.emplace_back(u, v, i);
        else {
            add(u);
            output(i);
            erase(u);
        }
    }
    if (queries.empty()) return;
    int length = n + (n - 1);
    vector<int> tin(n, -1), head(n), tour(length);
    int top = n;
    tour[length - 1] = root;
    head[--top] = 0;
    for (int i = 0; i < n; ++i) {
        assert(top < n);
        int v = tour[n - 1 + top], depth = head[top];
        ++top;
        int p = tin[v], t = 2 * i - depth;
        assert((t >> 1) < top);
        tin[v] = t;
        tour[t] = v;
        if (p != -1 && tin[p] == t - 1) head[t >> 1] = head[(t - 1) >> 1];
        else {
            head[t >> 1] = t;
            if (p != -1) tour[t - 1] = tin[p];
        }
        for (int j = (int)g[v].size() - 1; j >= 0; --j) {
            int u = g[v][j];
            assert(0 <= u && u < n);
            if (u == p) continue;
            assert(top > i + 1);
            tin[u] = v;
            head[--top] = depth + 1;
            tour[n - 1 + top] = u;
        }
    }
    assert(top == n);
    for (auto &q : queries) {
        q.l = tin[q.l];
        q.r = tin[q.r];
        if (q.l > q.r) swap(q.l, q.r);
    }
    tin.clear();
    mo_detail::order(length, queries, 0);
    auto enter = [&](int i) {
        assert(tour[i] >= 0);
        add(tour[i]);
        tour[i] = -1 - tour[i];
    };
    auto leave = [&](int i) {
        assert(tour[i] < 0);
        tour[i] = -1 - tour[i];
        erase(tour[i]);
    };
    auto step = [&](int from, int to) {
        if (tour[to] < 0) leave(from);
        else enter(to);
        return to;
    };
    auto segment = [&](int &i, int j) {
        int d = i < j ? 1 : -1;
        while (i != j && tour[i + d] < 0) {
            leave(i);
            i += d;
        }
        while (i != j) {
            i += d;
            enter(i);
        }
    };
    auto up = [&](int h) { return tour[h - 1]; };
    auto &stack = tin;
    auto walk = [&](int from, int to) {
        while (head[from >> 1] != head[to >> 1]) {
            if (from > to) {
                segment(from, head[from >> 1]);
                from = step(from, up(from));
            } else {
                stack.push_back(to);
                to = up(head[to >> 1]);
            }
        }
        segment(from, to);
        while (!stack.empty()) {
            int next = stack.back(), h = head[next >> 1];
            stack.pop_back();
            from = step(from, h);
            segment(from, next);
        }
    };
    enter(0);
    int l = 0, r = 0;
    for (auto q : queries) {
        if (l != q.l) walk(l, q.l);
        if (r != q.r) walk(r, q.r);
        l = q.l;
        r = q.r;
        output(q.no);
    }
    walk(l, r);
    leave(r);
}

#endif

/**
 * @brief 木上パスのMo
 */
