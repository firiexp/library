#ifndef FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_ENUMERATE_TRIANGLES_CPP
#define FIRIEXP_LIBRARY_GRAPH_SUBGRAPH_ENUMERATE_TRIANGLES_CPP

template<class F>
void enumerate_triangles(int n, const vector<pair<int, int>> &edges, F &&callback) {
    vector<int> degree(n);
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        ++degree[u];
        ++degree[v];
    }
    const int threshold = max(32, int(sqrt(edges.size() / 16)));
    vector<int> high;
    bool has_light = false;
    for (int u = 0; u < n; ++u) {
        if (degree[u] >= threshold) high.push_back(u);
        else if (degree[u] >= 2) has_light = true;
    }

    int h = high.size();
    struct Range {
        size_t begin, end;
    };
    vector<Range> pos;
    vector<int> to;
    if (has_light) {
        pos.resize(n);
        size_t size = 0;
        for (int u = 0; u < n; ++u) {
            pos[u] = {size, size};
            size += degree[u];
        }
        to.resize(size);
        for (auto [u, v] : edges) {
            int du = degree[u], dv = degree[v];
            if (du > dv || (du == dv && u > v)) swap(u, v);
            to[pos[u].end++] = v;
        }
        auto &mark = degree;
        fill(mark.begin(), mark.end(), -1);
        int next = 0;
        for (int u = 0; u < n; ++u) {
            if (next < h && high[next] == u) {
                ++next;
                continue;
            }
            auto [begin, end] = pos[u];
            if (end - begin < 2) continue;
            for (size_t i = begin; i < end; ++i) mark[to[i]] = u;
            for (size_t i = begin; i < end; ++i) {
                int v = to[i];
                for (size_t j = pos[v].begin; j < pos[v].end; ++j) {
                    int w = to[j];
                    if (mark[w] != u) continue;
                    int a = u, b = v, c = w;
                    if (a > b) swap(a, b);
                    if (b > c) swap(b, c);
                    if (a > b) swap(a, b);
                    callback(a, b, c);
                }
            }
        }
    }
    if (h < 3) return;

    int blocks = (h + 63) / 64;
    vector<uint64_t> adj(size_t(h) * blocks);
    auto row = [&](int i) { return adj.data() + size_t(i) * blocks; };
    auto link = [&](int i, int j) {
        if (i > j) swap(i, j);
        row(i)[j / 64] |= 1ULL << (j % 64);
    };
    auto &id = degree;
    if (!has_light) fill(id.begin(), id.end(), -1);
    for (int i = 0; i < h; ++i) id[high[i]] = i;
    if (has_light) {
        for (int i = 0; i < h; ++i) {
            auto [begin, end] = pos[high[i]];
            for (size_t k = begin; k < end; ++k) link(i, id[to[k]]);
        }
    } else {
        for (auto [u, v] : edges) {
            if (id[u] >= 0 && id[v] >= 0) link(id[u], id[v]);
        }
    }
    auto emit = [&](int i, int j, int k) {
        int a = high[i], b = high[j], c = high[k];
        callback(a, b, c);
    };
    for (int i = 0; i < h; ++i) {
        auto a = row(i);
        for (int k = i / 64; k < blocks; ++k) {
            for (uint64_t s = a[k]; s; s &= s - 1) {
                int j = 64 * k + __builtin_ctzll(s);
                auto b = row(j);
                for (int l = k; l < blocks; ++l) {
                    uint64_t t = a[l] & b[l];
                    if (t == ~uint64_t(0)) {
                        for (int p = 0; p < 64; ++p) emit(i, j, 64 * l + p);
                    } else {
                        for (; t; t &= t - 1) {
                            emit(i, j, 64 * l + __builtin_ctzll(t));
                        }
                    }
                }
            }
        }
    }
}

#endif

/**
 * @brief 無向グラフの三角形列挙
 */
