#include "SCC.cpp"

vector<int> incremental_scc(int n, const vector<pair<int, int>> &edges) {
    struct Edge {
        int from, to, id;
    };
    int m = edges.size();
    vector<Edge> work(m);
    for (int i = 0; i < m; ++i) work[i] = {edges[i].first, edges[i].second, i};
    vector<int> answer(m), index(n);

    auto split = [&](int first, int last, int prefix) {
        for (int i = first; i < last; ++i) index[work[i].from] = index[work[i].to] = -1;
        int count = 0;
        auto renumber = [&](int v) {
            if (index[v] == -1) index[v] = count++;
            return index[v];
        };
        for (int i = first; i < last; ++i) {
            work[i].from = renumber(work[i].from);
            work[i].to = renumber(work[i].to);
        }
        SCC scc(count);
        for (int i = first; i < last; ++i) {
            const auto &e = work[i];
            if (e.id < prefix) scc.add_edge(e.from, e.to);
        }
        scc.build(false);
        int cut = first;
        for (int i = first; i < last; ++i) {
            auto &e = work[i];
            int a = scc[e.from], b = scc[e.to];
            if (a == b) {
                swap(work[cut++], e);
            } else {
                e.from = a;
                e.to = b;
            }
        }
        return cut;
    };
    auto solve = [&](auto &&self, int first, int last, int lo, int hi) -> void {
        if (first == last) return;
        if (lo == hi) {
            for (int i = first; i < last; ++i) answer[work[i].id] = lo <= m ? lo : -1;
            return;
        }
        int mid = lo + (hi - lo) / 2;
        int cut = split(first, last, mid);
        self(self, first, cut, lo, mid);
        self(self, cut, last, mid + 1, hi);
    };
    solve(solve, 0, m, 0, m + 1);
    return answer;
}

/**
 * @brief 辺追加時の強連結成分の合流時刻
 */
