#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BFS01_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_BFS01_CPP

#include "../basic/edge.cpp"

template <typename T>
vector<T> bfs01(int s, const vector<vector<edge<T>>> &G) {
    int n = G.size();
    assert(0 <= s && s < n);
    vector<T> d(n, INF<T>);
    deque<int> q;
    d[s] = T(0);
    q.push_back(s);
    int depth = 0;
    while (!q.empty()) {
        T level = T(depth++);
        int left = q.size();
        while (left) {
            --left;
            int v = q.front();
            q.pop_front();
            if (!(d[v] == level)) continue;
            for (const auto &e : G[v]) {
                assert(0 <= e.to && e.to < n && (e.cost == T(0) || e.cost == T(1)));
                T nd = level + e.cost;
                if (d[e.to] <= nd) continue;
                d[e.to] = nd;
                if (e.cost == T(0)) {
                    q.push_front(e.to);
                    ++left;
                } else {
                    q.push_back(e.to);
                }
            }
        }
    }
    return d;
}

#endif

/**
 * @brief 01-BFS
 */
