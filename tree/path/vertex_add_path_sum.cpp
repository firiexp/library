#ifndef FIRIEXP_LIBRARY_TREE_PATH_VERTEX_ADD_PATH_SUM_CPP
#define FIRIEXP_LIBRARY_TREE_PATH_VERTEX_ADD_PATH_SUM_CPP

template<class T>
class VertexAddPathSum {
    using U = conditional_t<is_integral_v<T> && sizeof(T) <= 8,
                            conditional_t<(sizeof(T) <= 4), unsigned, unsigned long long>, T>;
#if defined(__SIZEOF_INT128__)
    using Value = conditional_t<is_same_v<T, __int128_t>, __uint128_t, U>;
#else
    using Value = U;
#endif
    struct Node {
        int l, r;
        unsigned mask;
    };
    vector<Node> node;
    vector<int> above;
    vector<Value> weights, data;

    static constexpr bool packed = is_unsigned_v<Value> && sizeof(Value) <= 8;
    static constexpr int shift = packed ? 4 : 2;
    static constexpr int width = 1 << shift;

    int center = -1;
    bool upper = false;

    void build_line() {
        for (int i = 0; i < int(data.size()); ++i) {
            int j = i | (i + 1);
            if (j < int(data.size())) data[j] += data[i];
        }
    }

    static size_t length(unsigned n) { return size_t(n | (width - 1)) + 1; }

    void range_add(int l, int r, Value x) {
        unsigned n = node.size();
        auto *p = data.data();
        upper |= (l ^ r) >= width;
        while ((l ^ r) >= width) {
            int a = l & -width, b = r & -width;
            if constexpr (packed) {
                static constexpr auto masks = [] {
                    array<Value, width * 2> a{};
                    for (int i = 0; i < width; ++i) a[i] = ~Value(0);
                    return a;
                }();
                int dx = width - (l & (width - 1)), dy = width - (r & (width - 1));
                for (int i = 0; i < width; ++i) p[a + i] -= x & masks[dx + i];
                for (int i = 0; i < width; ++i) p[b + i] += x & masks[dy + i];
            } else {
                for (int i = a; i < l; ++i) p[i] -= x;
                for (int i = b; i < r; ++i) p[i] += x;
            }
            l >>= shift;
            r >>= shift;
            p += length(n);
            n >>= shift;
        }
        while (l < r) p[l++] += x;
    }

    T path(int a, int b, int w) const {
        Value z = weights[w] + (data[a] - data[w]) + (data[b] - data[w]);
        if (!upper) return convert(z);
        auto *p = data.data();
        unsigned n = node.size();
        while (n >= width) {
            a >>= shift;
            b >>= shift;
            w >>= shift;
            p += length(n);
            n >>= shift;
            z += (p[a] - p[w]) + (p[b] - p[w]);
        }
        return convert(z);
    }

    static T convert(Value x) {
        if constexpr (sizeof(T) <= 8 && is_integral_v<T> && is_signed_v<T> && numeric_limits<T>::is_bounded) {
            if (x > Value(numeric_limits<T>::max())) return T(-1 - static_cast<long long>(~x));
        }
#if defined(__SIZEOF_INT128__)
        if constexpr (is_same_v<T, __int128_t>) {
            if (x >> 127) return -1 - __int128_t(~x);
        }
#endif
        return T(x);
    }

    static unsigned high(unsigned x) {
#if defined(__GNUC__) || defined(__clang__)
        return 1u << (31 - __builtin_clz(x));
#else
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return x - (x >> 1);
#endif
    }

    int enter(const Node &v, unsigned bit) const {
        unsigned below = v.mask & (bit - 1);
        if (!below) return v.l;
        unsigned child = high(below);
        return above[(v.r & -child) | child];
    }

    int lca(const Node &a, const Node &b) const {
        unsigned split = high((a.l + 1) ^ (b.l + 1));
        unsigned both = a.mask & b.mask & -split;
        assert(both);
        unsigned bit = both & -both;
        return min(enter(a, bit), enter(b, bit));
    }

public:
    VertexAddPathSum(const vector<pair<int, int>> &edges, const vector<T> &values, int root = 0) {
        int n = int(values.size());
        assert(n >= 0 && size_t(n) == values.size() && edges.size() == size_t(max(0, n - 1)));
        if (!n) return;
        assert(0 <= root && root < n);
        for ([[maybe_unused]] auto [a, b] : edges) {
            assert(0 <= a && a < n && 0 <= b && b < n && a != b);
        }
        if (n >= 3) {
            auto [a, b] = edges[0];
            auto [c, d] = edges[1];
            center = (a == c || a == d) ? a : b;
            auto incident = [&](const auto &e) { return e.first == center || e.second == center; };
            if (all_of(edges.begin(), edges.end(), incident)) {
                data.assign(values.begin(), values.end());
                return;
            }
            center = -1;
        }
        int i = 1;
        while (i < n - 1 && edges[i - 1].second == edges[i].first) ++i;
        if (i >= n - 1) {
            above.resize(n);
            data.resize(n);
            int first = n == 1 ? 0 : edges[0].first;
            above[first] = 0;
            data[0] = Value(values[first]);
            for (int j = 1; j < n; ++j) {
                int v = edges[j - 1].second;
                data[j] = Value(values[v]);
                above[v] = j;
            }
            build_line();
            return;
        }
        int top = edges[0].first;
        bool rev = edges[1].second == top || edges[1].second == edges[0].second;
        if (rev) top = edges[0].second;
        node.resize(n);
        above.resize(size_t(n) + 1);
        {
            vector<int> size(n, 1);
            for (int j = n - 2; j >= 0; --j) {
                auto [u, v] = edges[j];
                if (rev) swap(u, v);
                assert(size[u] <= n - size[v]);
                size[u] += size[v];
            }
            auto visit = [&](int u, int v) {
                assert(node[u].mask && !node[v].mask && size[u] <= n - size[v]);
                int l = size[u], r = l + size[v];
                size[u] = r;
                size[v] = l + 1;
                unsigned bit = high(l ^ r), label = r & -bit;
                node[v] = {l, r, node[u].mask | bit};
                if (!(node[u].mask & bit)) above[label] = node[u].l;
            };
            if (size[top] == n) {
                node[top] = {0, n, high(n)};
                size[top] = 1;
                for (auto [u, v] : edges) {
                    if (rev) swap(u, v);
                    visit(u, v);
                }
            } else {
                fill(size.begin(), size.end(), 1);
                for (auto [u, v] : edges) {
                    node[u].l ^= v;
                    node[v].l ^= u;
                    ++node[u].r;
                    ++node[v].r;
                }
                if (all_of(node.begin(), node.end(), [](const Node &v) { return v.r <= 2; })) {
                    int prev = 0, v = 0;
                    while (v < n && node[v].r != 1) ++v;
                    assert(v < n);
                    data.resize(n);
                    for (int j = 0; j < n; ++j) {
                        above[v] = j;
                        data[j] = Value(values[v]);
                        int next = node[v].l ^ prev;
                        prev = v;
                        v = next;
                    }
                    vector<Node>().swap(node);
                    build_line();
                    return;
                }
                vector<int> order;
                order.reserve(n - 1);
                for (int j = 0; j < n; ++j) {
                    int v = j;
                    while (node[v].r == 1 && v != root) {
                        int u = node[v].l;
                        order.push_back(v);
                        --node[v].r;
                        --node[u].r;
                        node[u].l ^= v;
                        size[u] += size[v];
                        v = u;
                    }
                }
                assert(int(order.size()) == n - 1 && size[root] == n);
                node[root] = {0, n, high(n)};
                size[root] = 1;
                for (auto it = order.rbegin(); it != order.rend(); ++it) visit(node[*it].l, *it);
            }
        }
        size_t total = 0;
        for (unsigned j = n; j; j >>= shift) total += length(j);
        data.resize(total);
        weights.resize(n);
        for (int v = 0; v < n; ++v) {
            int l = node[v].l, r = node[v].r;
            weights[l] = Value(values[v]);
            data[l] += weights[l];
            if (r < n) data[r] -= weights[l];
        }
        for (int v = 1; v < n; ++v) data[v] += data[v - 1];
    }

    void add(int v, T x) {
        assert(0 <= v && size_t(v) < (node.empty() ? data.size() : node.size()));
        if (node.empty()) {
            if (center >= 0) {
                data[v] += Value(x);
                return;
            }
            for (int i = above[v]; size_t(i) < data.size(); i |= i + 1) data[i] += Value(x);
            return;
        }
        const auto &a = node[v];
        weights[a.l] += Value(x);
        range_add(a.l, a.r, Value(x));
    }

    T query(int u, int v) const {
        assert(min(u, v) >= 0 && size_t(max(u, v)) < (node.empty() ? data.size() : node.size()));
        if (node.empty()) {
            if (center >= 0) {
                if (u == v) return convert(data[u]);
                Value z = data[u] + data[v];
                if (u != center && v != center) z += data[center];
                return convert(z);
            }
            int i = above[u], j = above[v];
            int a = min(i, j), b = max(i, j) + 1;
            Value pos = Value(0), neg = Value(0);
            for (; b > a; b &= b - 1) pos += data[b - 1];
            for (; a > b; a &= a - 1) neg += data[a - 1];
            return convert(pos - neg);
        }
        auto a = node[u], b = node[v];
        if (u == v) return convert(weights[a.l]);
        int w = lca(a, b);
        return path(a.l, b.l, w);
    }
};

#endif

/**
 * @brief 木の頂点加算・パス和
 */
