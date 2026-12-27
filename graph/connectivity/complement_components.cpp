#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_COMPLEMENT_COMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_COMPLEMENT_COMPONENTS_CPP

namespace graph_detail {
template<class Neighbors>
void collect_complement(vector<vector<int>> &components, vector<int> &remaining,
                        Neighbors neighbors, size_t processed = 0) {
    while (!remaining.empty()) {
        auto &part = processed ? components.back() : components.emplace_back();
        if (!processed) {
            part.push_back(remaining.back());
            remaining.pop_back();
        }
        for (size_t i = processed; i < part.size() && !remaining.empty(); ++i) {
            auto adjacent = neighbors(part[i]);
            auto first = remove_if(remaining.begin(), remaining.end(), [&](int u) {
                if (adjacent(u)) return false;
                part.push_back(u);
                return true;
            });
            remaining.erase(first, remaining.end());
        }
        processed = 0;
    }
}
}

inline vector<vector<int>> complement_components(const vector<vector<int>> &g) {
    assert(g.size() <= size_t(numeric_limits<int>::max()));
    int n = g.size();
    vector<vector<int>> components;
    if (n <= 1) {
        if (n) {
            assert(g[0].empty());
            components.emplace_back(1, 0);
        }
        return components;
    }
    vector<int> remaining(n);
    int count = 0, tail = n, low = n, high = 0;
    for (int v = 0; v < n; ++v) {
        assert(g[v].size() < g.size());
        int degree = g[v].size();
        if (degree == n - 1) {
            remaining[--tail] = v;
            continue;
        }
        remaining[count++] = v;
        low = min(low, degree);
        high = max(high, degree);
    }
    assert(count == tail);
    if (count != n) {
        components.reserve(n - count + (count > 0));
        for (int i = count; i < n; ++i) components.emplace_back(1, remaining[i]);
    }
    remaining.resize(count);
    if (remaining.empty()) return components;
    if (low - int(components.size()) < n - high) {
        components.push_back(std::move(remaining));
        return components;
    }
    auto pivot = find_if(remaining.begin(), remaining.end(), [&](int v) { return int(g[v].size()) == low; });
    swap(*pivot, remaining.back());
    vector<int> marked(n, -1);
    graph_detail::collect_complement(components, remaining, [&](int v) {
        for (int u : g[v]) {
            assert(0 <= u && u < n && u != v);
            marked[u] = v;
        }
        return [&, v](int u) { return marked[u] == v; };
    });
    return components;
}

inline vector<vector<int>> complement_components(int n, const vector<pair<int, int>> &edges) {
    assert(n >= 0);
    assert(all_of(edges.begin(), edges.end(), [n](const auto &e) {
        return 0 <= e.first && e.first < n && 0 <= e.second && e.second < n && e.first != e.second;
    }));
    if (!n) return {};
    vector<vector<int>> components;
    if (edges.empty() || edges.size() < size_t(n - 1)) {
        components.emplace_back(n);
        iota(components[0].begin(), components[0].end(), 0);
        return components;
    }
    if (edges.size() == 1ULL * n * (n - 1) / 2) {
        components.reserve(n);
        for (int v = 0; v < n; ++v) components.emplace_back(1, v);
        return components;
    }
    vector<int> degree, part, high;
    if (4 * edges.size() >= 1ULL * n * n) {
        high.resize(n);
        iota(high.begin(), high.end(), 0);
    } else {
        degree.resize(n);
        for (auto [u, v] : edges) {
            assert(degree[u] < n - 1 && degree[v] < n - 1);
            ++degree[u];
            ++degree[v];
        }
        int low = *min_element(degree.begin(), degree.end());
        part.reserve(n);
        high.reserve(4 * edges.size() / n);
        for (int v = 0; v < n; ++v) {
            if (degree[v] == n - 1) components.emplace_back(1, v);
            else if (degree[v] < n - low) part.push_back(v);
            else high.push_back(v);
        }
    }
    size_t processed = part.size();
    if (processed) components.push_back(std::move(part));
    if (high.empty()) return components;

    int h = high.size();
    vector<int> id(n, -1);
    for (int i = 0; i < h; ++i) id[high[i]] = i;
    size_t width = (size_t(h) + 63) / 64;
    vector<unsigned long long> adjacent(width * h);
    auto record = [&](int i, int j) {
        adjacent[i * width + j / 64] |= 1ULL << (j % 64);
        adjacent[j * width + i / 64] |= 1ULL << (i % 64);
    };
    if (h == n) {
        for (auto [u, v] : edges) record(u, v);
    } else {
        for (auto [u, v] : edges) {
            int i = id[u], j = id[v];
            if (i < 0 || j < 0) continue;
            record(i, j);
            --degree[u];
            --degree[v];
        }
        int keep = 0;
        for (int v : high) {
            if (degree[v] == n - h) high[keep++] = v;
            else {
                assert(processed);
                components.back().push_back(v);
            }
        }
        high.resize(keep);
    }
    graph_detail::collect_complement(components, high, [&](int v) {
        size_t row = id[v] * width;
        return [&, row](int u) { return adjacent[row + id[u] / 64] >> (id[u] % 64) & 1; };
    }, processed);
    return components;
}

#endif

/**
 * @brief 補グラフの連結成分
 */
