#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_COMPLEMENT_COMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_COMPLEMENT_COMPONENTS_CPP

vector<vector<int>> complement_components(const vector<vector<int>> &g) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    int n = g.size();
    vector<vector<int>> components;
    vector<int> remaining;
    remaining.reserve(n);
    int low = n, high = 0;
    for (int v = 0; v < n; ++v) {
        assert(g[v].size() < g.size());
        int degree = g[v].size();
        if (degree == n - 1) {
            components.push_back({v});
        } else {
            remaining.push_back(v);
            low = min(low, degree);
            high = max(high, degree);
        }
    }
    if (remaining.empty()) return components;
    if (low - int(components.size()) < n - high) {
        components.push_back(std::move(remaining));
        return components;
    }
    auto pivot = find_if(remaining.begin(), remaining.end(), [&](int v) { return int(g[v].size()) == low; });
    swap(*pivot, remaining.back());
    vector<int> marked(n, -1);
    while (!remaining.empty()) {
        auto &part = components.emplace_back();
        part.push_back(remaining.back());
        remaining.pop_back();
        for (size_t i = 0; i < part.size() && !remaining.empty(); ++i) {
            int v = part[i];
            for (int u : g[v]) {
                assert(0 <= u && u < n && u != v);
                marked[u] = v;
            }
            int keep = 0;
            for (int u : remaining) {
                if (marked[u] == v) remaining[keep++] = u;
                else part.push_back(u);
            }
            remaining.resize(keep);
        }
    }
    return components;
}

#endif

/**
 * @brief 補グラフの連結成分
 */
