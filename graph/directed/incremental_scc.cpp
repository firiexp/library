#ifndef FIRIEXP_LIBRARY_GRAPH_DIRECTED_INCREMENTAL_SCC_CPP
#define FIRIEXP_LIBRARY_GRAPH_DIRECTED_INCREMENTAL_SCC_CPP

#include "scc.cpp"

inline vector<int> incremental_scc(int n, const vector<pair<int, int>>& edges) {
    struct Edge {
        int from, to, id;
    };
    int m = edges.size();
    vector<int> answer(m, -1);
    vector<Edge> work;
    work.reserve(m);
    for (int i = 0; i < m; ++i) {
        auto [u, v] = edges[i];
        if (u == v) answer[i] = 0;
        else work.push_back({u, v, i});
    }

    if (work.empty()) return answer;
    scc_detail::CSR g;
    vector<int> index(n), active, used, cmp;
    auto decompose = [&](int first, int last, int end, int& size) {
        if (end == last || size > 2LL * (last - first)) {
            for (int i = first; i < last; ++i) index[work[i].from] = index[work[i].to] = -1;
            size = 0;
            auto renumber = [&](int& v) {
                if (index[v] == -1) index[v] = size++;
                v = index[v];
            };
            for (int i = first; i < last; ++i) {
                renumber(work[i].from);
                renumber(work[i].to);
            }
        }
        g.start.assign(size + 1, 0);
        for (int i = first; i < end; ++i) ++g.start[work[i].from];
        for (int i = 1; i <= size; ++i) g.start[i] += g.start[i - 1];
        g.elist.resize(g.start[size]);
        for (int i = first; i < end; ++i) {
            const auto& e = work[i];
            g.elist[--g.start[e.from]] = e.to;
        }
        return scc_detail::decompose(g, active, used, cmp);
    };

    int count = 0;
    {
        int k = decompose(0, work.size(), work.size(), n);
        if (k == n) return answer;
        vector<int> vertices_minus_edges(k), latest(k);
        for (int c : cmp) ++vertices_minus_edges[c];
        for (auto e : work) {
            int c = cmp[e.from];
            if (c == cmp[e.to]) {
                --vertices_minus_edges[c];
                latest[c] = e.id + 1;
            }
        }
        for (auto e : work) {
            int c = cmp[e.from];
            if (c != cmp[e.to]) continue;
            if (vertices_minus_edges[c] == 0) answer[e.id] = latest[c];
            else work[count++] = e;
        }
    }

    vector<Edge> right;
    right.reserve(count);
    auto solve = [&](auto&& self, int first, int last, int lo, int hi, int size) -> void {
        if (first == last) return;
        auto bound = [&](int t) {
            return int(lower_bound(work.begin() + first, work.begin() + last, t,
                                   [](const Edge& e, int x) { return e.id < x; }) - work.begin());
        };
        int l = bound(lo - 1), r = bound(hi);
        assert(l < r);
        if (l + 1 == r || last - first == 2) {
            int time = work[r - 1].id + 1;
            for (int i = first; i < last; ++i) answer[work[i].id] = time;
            return;
        }
        int mid = l + (r - l - 1) / 2, time = work[mid].id + 1;
        int parts = decompose(first, last, mid + 1, size);
        int cut = first;
        if (parts == 1) cut = last;
        else if (parts < size) {
            right.clear();
            for (int i = first; i < last; ++i) {
                auto e = work[i];
                int a = cmp[e.from], b = cmp[e.to];
                if (a == b) work[cut++] = e;
                else right.push_back({a, b, e.id});
            }
            copy(right.begin(), right.end(), work.begin() + cut);
        }
        self(self, first, cut, lo, time, size);
        self(self, cut, last, time + 1, hi, parts);
    };
    solve(solve, 0, count, 2, m, n);
    return answer;
}

#endif

/**
 * @brief 辺追加時の強連結成分の合流時刻
 */
