#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_KRUSKAL_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_KRUSKAL_CPP

#include "../../datastructure/unionfind/unionfind.cpp"

template <class T>
struct KruskalEdge {
    int from, to, idx;
    T cost;

    KruskalEdge(int from, int to, T cost, int idx = -1) : from(from), to(to), idx(idx), cost(cost) {}
};

template <class T>
struct KruskalResult {
    bool exists;
    T cost;
    vector<int> edge_id;
};

namespace kruskal_detail {
template<class T, class F>
inline void stable_sort_by(vector<KruskalEdge<T>> &edges, vector<KruskalEdge<T>> &tmp, F key) {
    int m = int(edges.size());
    if (m < 2) return;
    auto lo = key(edges[0]), hi = lo;
    int descents = 0;
    for (int i = 1; i < m; ++i) {
        auto x = key(edges[i]);
        descents += key(edges[i - 1]) > x;
        lo = min(lo, x);
        hi = max(hi, x);
    }
    if (!descents) return;
    if (descents == m - 1) {
        reverse(edges.begin(), edges.end());
        return;
    }
    if (m < 1024) {
        stable_sort(edges.begin(), edges.end(), [&](const auto &x, const auto &y) { return key(x) < key(y); });
        return;
    }
    using U = conditional_t<(sizeof(lo) <= 4), unsigned, unsigned long long>;
    if (tmp.empty()) tmp.assign(m, edges[0]);
    for (U span = U(hi) - U(lo), shift = 0; span; shift += 11, span >>= 11) {
        auto digit = [&](const auto &e) { return ((U(key(e)) - U(lo)) >> shift) & 2047; };
        int pos[2049]{};
        for (const auto &e : edges) ++pos[digit(e) + 1];
        if (pos[1] == m) continue;
        for (int i = 1; i < 2048; ++i) pos[i] += pos[i - 1];
        for (const auto &e : edges) tmp[pos[digit(e)]++] = e;
        edges.swap(tmp);
    }
}

using Key = unsigned long long;

template<class T, class U>
inline T convert(U total) {
    if constexpr (is_integral_v<T> && is_signed_v<T> && sizeof(T) <= 8) {
        if (total >> 63) return T(-1 - static_cast<long long>(~total));
    }
#if defined(__SIZEOF_INT128__)
    if constexpr (is_same_v<T, __int128_t>) {
        if (total >> 127) return -1 - __int128_t(~total);
    }
#endif
    return T(total);
}

template<class T>
struct Forest {
#if defined(__SIZEOF_INT128__)
    using Total = conditional_t<is_same_v<T, __int128_t>, __uint128_t, T>;
#else
    using Total = T;
#endif
    using Acc = conditional_t<is_integral_v<T> && sizeof(T) <= 8, Key, Total>;
    UnionFind uf;
    vector<int> ids;
    Acc cost = Acc(0);

    explicit Forest(int n) : uf(n) { ids.reserve(n - 1); }

    template<class U>
    bool take(const KruskalEdge<U> &e) {
        if (uf.unite(e.from, e.to)) {
            cost += Acc(e.cost);
            ids.push_back(e.idx);
        }
        return uf.count() == 1;
    }

    KruskalResult<T> result() {
        if (uf.count() != 1) return {false, T(0), {}};
        return {true, convert<T>(cost), std::move(ids)};
    }
};

template<class T>
inline vector<Key> sort_keys(vector<KruskalEdge<T>> &a, T low, unsigned span,
                             int shift, vector<pair<int, int>> &adj) {
    constexpr int width = 10, mask = (1 << width) - 1;
    int m = int(a.size());
    vector<Key> one(m);
    int hist[4][mask + 2]{};
    for (int i = 0; i < m; ++i) {
        unsigned x = unsigned((Key(a[i].cost) - Key(low)) >> shift);
        ++hist[0][(x & mask) + 1];
        ++hist[1][((x >> width) & mask) + 1];
        ++hist[2][((x >> (2 * width)) & mask) + 1];
        if (span >> (3 * width)) ++hist[3][(x >> (3 * width)) + 1];
    }
    adj.resize(m);
    vector<Key> two;
    for (int b = 0; span; ++b, span >>= width) {
        auto &freq = hist[b];
        for (int i = 1; i <= mask; ++i) freq[i] += freq[i - 1];
        if (!b) {
            for (int i = 0; i < m; ++i) {
                unsigned x = unsigned((Key(a[i].cost) - Key(low)) >> shift);
                one[freq[x & mask]++] = (Key(x) << 32) | i;
                adj[i] = {a[i].from, a[i].to};
            }
            vector<KruskalEdge<T>>().swap(a);
            if (span > mask) two.resize(m);
        } else {
            for (Key x : one) two[freq[(x >> (32 + b * width)) & mask]++] = x;
            one.swap(two);
        }
    }
    return one;
}

template<class T>
inline KruskalResult<T> radix_mst(int n, vector<KruskalEdge<T>> &edges) {
    int m = int(edges.size());
    Key diff = 0;
    bool ordered = true, natural = true;
    T low = edges[0].cost, high = low;
    int down = 0, last = edges[0].idx;
    T prev = low;
    for (int i = 0; i < m; ++i) {
        auto &e = edges[i];
        if (e.idx == -1) e.idx = i;
        natural &= e.idx == i;
        ordered &= last <= e.idx;
        down += e.cost < prev;
        prev = e.cost;
        last = e.idx;
        diff |= Key(e.cost) ^ Key(edges[0].cost);
        low = min(low, e.cost);
        high = max(high, e.cost);
    }
    Key span = Key(high) - Key(low);
    bool dense = m >= 4096 && n <= m / 6;
    if (down > 1 && down < m - 1) {
        int shift = 0;
        while (diff && !(diff & 1)) {
            diff >>= 1;
            ++shift;
        }
        if (m >= 2048 && (span >> shift) < 16384) {
            if (!ordered) {
                vector<KruskalEdge<T>> tmp;
                stable_sort_by(edges, tmp, [](const auto &e) { return e.idx; });
            }
            int width = int(span >> shift) + 1;
            vector<int> pos(width + 1);
            auto digit = [&](T x) { return int((Key(x) - Key(low)) >> shift); };
            for (const auto &e : edges) ++pos[digit(e.cost) + 1];
            for (int j = 1; j < width; ++j) pos[j] += pos[j - 1];
            vector<int> row(m);
            for (int i = 0; i < m; ++i) row[pos[digit(edges[i].cost)]++] = i;
            Forest<T> f(n);
            for (int i = 0; i < m; ++i) {
#if defined(__GNUC__) || defined(__clang__)
                if (m - i > 16) __builtin_prefetch(&edges[row[i + 16]]);
#endif
                if (f.take(edges[row[i]])) break;
            }
            return f.result();
        }
        if (natural && !dense && sizeof(T) > 4 && (span >> shift) <= ~0u) {
            vector<pair<int, int>> adj;
            auto ids = sort_keys(edges, low, unsigned(span >> shift), shift, adj);
            Forest<T> f(n);
            for (int i = 0; i < m; ++i) {
#if defined(__GNUC__) || defined(__clang__)
                if (m - i > 20) __builtin_prefetch(&adj[unsigned(ids[i + 20])]);
#endif
                Key x = ids[i];
                const auto &e = adj[unsigned(x)];
                Key cost = ((x >> 32) << shift) + Key(low);
                if (f.take(KruskalEdge<Key>(e.first, e.second, cost, int(unsigned(x))))) break;
            }
            return f.result();
        }
    }
    if (down == m - 1) {
        Forest<T> f(n);
        for (int i = m - 1; i >= 0; --i) if (f.take(edges[i])) break;
        return f.result();
    }
    if (ordered && down == 1) {
        Forest<T> f(n);
        int split = 1;
        while (!(edges[split].cost < edges[split - 1].cost)) ++split;
        int i = 0, j = split;
        while (i < split || j < m) {
            int k = j < m && (i == split || edges[j].cost < edges[i].cost) ? j++ : i++;
            if (f.take(edges[k])) break;
        }
        return f.result();
    }
    auto sort_part = [&](auto &part) {
        vector<KruskalEdge<T>> tmp;
        if (!ordered) stable_sort_by(part, tmp, [](const auto &e) { return e.idx; });
        stable_sort_by(part, tmp, [](const auto &e) { return e.cost; });
    };
    vector<KruskalEdge<T>> light;
    if (dense && down) {
        int shift = 0;
        while ((span >> shift) >= 2048) ++shift;
        auto bin = [&](const auto &e) { return int((Key(e.cost) - Key(low)) >> shift); };
        int freq[2048]{};
        for (const auto &e : edges) ++freq[bin(e)];
        int k = 0, len = 0, target = n * (n <= m / 32 ? 5 : 2);
        while (len < target) len += freq[k++];
        if (len < m * 4LL / 5) {
            light.reserve(len);
            for (const auto &e : edges) if (bin(e) < k) light.push_back(e);
        }
    }
    if (!ordered || down) sort_part(light.empty() ? edges : light);
    Forest<T> f(n);
    if (!light.empty()) {
        for (const auto &e : light) if (f.take(e)) return f.result();
        vector<KruskalEdge<T>>().swap(light);
        vector<int> root(n);
        for (int i = 0; i < n; ++i) root[i] = f.uf.root(i);
        auto redundant = [&](const auto &e) { return root[e.from] == root[e.to]; };
        edges.erase(remove_if(edges.begin(), edges.end(), redundant), edges.end());
        sort_part(edges);
    }
    for (const auto &e : edges) if (f.take(e)) break;
    return f.result();
}
}

template<class T>
inline KruskalResult<T> kruskal(int n, vector<KruskalEdge<T>> edges) {
    int m = int(edges.size());
    assert(n >= 0 && m >= 0 && size_t(m) == edges.size());
    for ([[maybe_unused]] const auto &e : edges) {
        assert(0 <= e.from && e.from < n && 0 <= e.to && e.to < n);
    }
    if (n <= 1) return {true, T(0), {}};
    if (m < n - 1) return {false, T(0), {}};
    if constexpr (is_integral_v<T> && sizeof(T) <= 8) {
        if (m >= 1024) return kruskal_detail::radix_mst(n, edges);
    }
    for (int i = 0; i < m; ++i) if (edges[i].idx == -1) edges[i].idx = i;
    sort(edges.begin(), edges.end(), [](const auto &a, const auto &b) {
        if (b.cost < a.cost) return false;
        return a.cost < b.cost || a.idx < b.idx;
    });
    kruskal_detail::Forest<T> f(n);
    for (const auto &e : edges) if (f.take(e)) break;
    return f.result();
}

#endif

/**
 * @brief 最小全域木(Kruskal法)
 */
