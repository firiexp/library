#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_FREQUENCY_TABLE_OF_TREE_DISTANCE_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_FREQUENCY_TABLE_OF_TREE_DISTANCE_CPP

#include "../../math/convolution/integer_convolution.cpp"

namespace tree_distance_detail {
template<bool relabel = false, class Graph>
inline vector<long long> solve(int n, Graph &g) {
    if (n == 0) return {};

    vector<long long> ans(n);
    vector<int> sz(n), parent(n, -1), order(n);
    constexpr int limit = 64;
    int level[limit + 1]{}, height = 0;
    for (int i = 0, end = 1; i < n;) {
        assert(i < end);
        int last = end;
        if (height < limit) level[++height] = last;
        for (; i < last; ++i) {
            int v = order[i], before = end;
            for (int to : g[v]) if (to != parent[v]) {
                assert(0 <= to && to < n && end < n);
                parent[to] = v;
                order[end++] = to;
            }
            sz[i] = end - before;
        }
    }
    if (level[height] == n) {
        for (int dep = height - 1; dep >= 0; --dep) {
            int in = 0, out = 0;
            for (int i = level[dep]; i < level[dep + 1]; ++i) {
                int *a = parent.data() + out;
                a[0] = 1;
                int len = 1;
                for (int j = 0; j < sz[i]; ++j) {
                    int *b = order.data() + in;
                    int count = b[0];
                    b[0] = 1;
                    for (int u = 0; u < count; ++u) {
                        for (int v = 0; v < len; ++v) ans[u + v + 1] += 1LL * b[u] * a[v];
                    }
                    while (len <= count) a[len++] = 0;
                    for (int u = 0; u < count; ++u) a[u + 1] += b[u];
                    in += count;
                }
                a[0] = len;
                out += len;
            }
            parent.swap(order);
        }
        return ans;
    }
    if constexpr (relabel) {
        int child = 1, pos = 0;
        for (int i = 0; i < n; ++i) {
            order[i] = i;
            g.start[i] = pos;
            if (i) g.to[pos++] = parent[i];
            for (int j = 0; j < sz[i]; ++j) {
                parent[child] = i;
                g.to[pos++] = child++;
            }
        }
    }
    fill(sz.begin(), sz.end(), 1);
    for (int i = n - 1; i > 0; --i) sz[parent[order[i]]] += sz[order[i]];

    using Counts = vector<unsigned>;
    Counts total, cnt;
    vector<Counts> large;
    auto collect = [&](int root) {
        cnt.clear();
        order[0] = root;
        for (int i = 0, end = 1; i < end;) {
            int last = end;
            cnt.push_back(last - i);
            ans[cnt.size()] += last - i;
            while (i < last) {
                int v = order[i++];
                for (int to : g[v]) if (sz[to] && to != parent[v]) order[end++] = to;
            }
        }
    };
    auto merge_counts = [&](const Counts &a) {
        if (a.size() > total.size()) total.resize(a.size());
        for (size_t i = 0; i < a.size(); ++i) total[i] += a[i];
    };
    auto direct = [&](const Counts &a) {
        for (size_t i = 0; i < a.size(); ++i) {
            for (size_t j = 0; j < total.size(); ++j) ans[i + j + 2] += 1LL * a[i] * total[j];
        }
        merge_counts(a);
    };
    using NTT = BoundedConvolution::NTT1;
    auto combine = [&](int size) {
        sort(large.begin(), large.end(), [](const Counts &a, const Counts &b) {
            return a.size() < b.size();
        });
        size_t skip_until = 0;
        for (size_t i = 0; i < large.size();) {
            const auto &a = large[i];
            size_t len = 1;
            while (len < 2 * a.size() - 1) len *= 2;
            size_t end = i + 1;
            while (i >= skip_until && end < large.size() && 2 * large[end].size() - 1 <= len) ++end;
            const auto &ntt = BoundedConvolution::internal::ntt1();
            if (end - i >= 3 && len <= (1 << 23)) {
                skip_until = end;
                Counts sum = total;
                sum.resize(large[end - 1].size());
                for (size_t k = i; k < end; ++k) {
                    for (size_t j = 0; j < large[k].size(); ++j) sum[j] += large[k][j];
                }
                if (1LL * size * *max_element(sum.begin(), sum.end()) < NTT::MODV) {
                    vector<NTT::mint> prefix(len), product(len), next(len);
                    if (!total.empty()) {
                        copy(total.begin(), total.end(), prefix.begin());
                        ntt.ntt(prefix, false);
                    }
                    for (; i < end; ++i) {
                        copy(large[i].begin(), large[i].end(), next.begin());
                        fill(next.begin() + large[i].size(), next.end(), 0);
                        ntt.ntt(next, false);
                        for (size_t j = 0; j < len; ++j) {
                            product[j] += prefix[j] * next[j];
                            prefix[j] += next[j];
                        }
                    }
                    ntt.ntt(product, true);
                    auto scale = ntt.inv_size(len);
                    for (size_t j = 0; j < 2 * sum.size() - 1 && j + 2 < ans.size(); ++j) {
                        ans[j + 2] += (product[j] * scale).val;
                    }
                    total.swap(sum);
                    continue;
                }
            }
            ++i;
            if (total.size() <= 8 || total.size() * a.size() <= 16384) {
                direct(a);
                continue;
            }
            int runs = 1;
            for (size_t j = 1; j < a.size() && runs <= 4; ++j) runs += a[j - 1] != a[j];
            if (runs <= 4) {
                for (size_t l = 0, r; l < a.size(); l = r) {
                    r = l + 1;
                    while (r < a.size() && a[r] == a[l]) ++r;
                    long long sum = 0;
                    for (size_t j = l; j < r + total.size() - 1; ++j) {
                        if (j - l < total.size()) sum += total[j - l];
                        if (j >= r) sum -= total[j - r];
                        ans[j + 2] += sum * a[l];
                    }
                }
                merge_counts(a);
                continue;
            }
            auto add = [&](const auto &c) {
                for (size_t j = 0; j < c.size(); ++j) ans[j + 2] += c[j];
            };
            size_t need = total.size() + a.size() - 1;
            long long bound = 1LL * size * *max_element(a.begin(), a.end());
            if (bound < NTT::MODV && need <= (1 << 23)) {
                add(ntt.convolution(total, a));
            } else if (bound < 1LL * NTT::MODV * BoundedConvolution::NTT2::MODV && need <= (1 << 21)) {
                add(BoundedConvolution::convolution_u64(total, a));
            } else {
                add(ArbitraryConvolution::convolution_u64(total, a));
            }
            merge_counts(a);
        }
        large.clear();
    };

    auto solve = [&](auto &&self, int v) -> void {
        int size = sz[v];
        if (size <= 2) {
            if (size == 2) ++ans[1];
            return;
        }
        while (true) {
            int next = -1;
            for (int to : g[v]) if (sz[to] > size / 2) {
                next = to;
                break;
            }
            if (next == -1) break;
            sz[v] = size - sz[next];
            parent[v] = next;
            v = next;
        }
        sz[v] = 0;
        total.clear();
        int leaves = 0;
        for (int to : g[v]) if (sz[to]) {
            if (sz[to] == 1) {
                ++leaves;
                sz[to] = 0;
                continue;
            }
            collect(to);
            if (int(cnt.size()) == sz[to]) {
                for (int d = 1; d < sz[to]; ++d) ans[d] += sz[to] - d;
                sz[to] = 0;
            }
            if (cnt.size() <= 96) direct(cnt);
            else large.emplace_back(std::move(cnt));
        }
        if (!large.empty()) combine(size);
        if (leaves) {
            ans[1] += leaves;
            ans[2] += 1LL * leaves * (leaves - 1) / 2;
            for (size_t i = 0; i < total.size(); ++i) ans[i + 2] += 1LL * leaves * total[i];
        }
        for (int to : g[v]) if (sz[to]) self(self, to);
    };
    solve(solve, 0);
    return ans;
}
}

inline vector<long long> frequency_table_of_tree_distance(const vector<vector<int>> &g) {
    return tree_distance_detail::solve(g.size(), g);
}

inline vector<long long> frequency_table_of_tree_distance(int n, const vector<pair<int, int>> &edges) {
    assert(n >= 0 && edges.size() == size_t(n ? n - 1 : 0));
    if (n <= 1) return vector<long long>(n);
    struct Graph {
        vector<int> start, to;
        struct Range {
            const int *first, *last;
            const int *begin() const { return first; }
            const int *end() const { return last; }
        };
        Range operator[](int v) const {
            return {to.data() + start[v], to.data() + start[v + 1]};
        }
    };
    Graph g{vector<int>(n + 1), {}};
    for (auto [u, v] : edges) {
        assert(0 <= u && u < n && 0 <= v && v < n && u != v);
        ++g.start[u];
        ++g.start[v];
    }
    int hub = -1;
    for (int i = 0; i < n; ++i) if (g.start[i] > 2) {
        if (hub != -1) {
            hub = -2;
            break;
        }
        hub = i;
    }
    if (hub == -1) {
        assert(n <= 1 || count(g.start.begin(), g.start.begin() + n, 1) == 2);
        vector<long long> ans(n);
        for (int d = 1; d < n; ++d) ans[d] = n - d;
        return ans;
    }
    if (hub >= 0) {
        g.to.resize(n);
        for (auto [u, v] : edges) {
            g.to[u] ^= v;
            g.to[v] ^= u;
        }
        vector<int> count(n), lengths;
        for (int i = 0; i < n; ++i) if (g.start[i] == 1) {
            int len = 1;
            for (int prev = i, v = g.to[i]; v != hub; ++len) {
                assert(g.start[v] == 2);
                int next = g.to[v] ^ prev;
                prev = v;
                v = next;
            }
            if (++count[len] == 1) lengths.push_back(len);
        }
        vector<long long> ans(n);
        long long deg = g.start[hub];
        ans[1] = n - 1;
        ans[2] = deg * (deg - 1) / 2 - (n - 1 + deg);
        for (int x : lengths) {
            long long c = count[x];
            ans[x + 2] += (2 - deg) * c;
            if (2LL * x + 2 < n) ans[2 * x + 2] += c * (c - 1) / 2;
            for (int y : lengths) if (y < x && x + y + 2 < n) ans[x + y + 2] += c * count[y];
        }
        for (int k = 0; k < 2; ++k) for (int i = 1; i < n; ++i) ans[i] += ans[i - 1];
        return ans;
    }
    g.to.resize(2 * edges.size());
    for (int i = 1; i <= n; ++i) g.start[i] += g.start[i - 1];
    for (auto [u, v] : edges) {
        g.to[--g.start[u]] = v;
        g.to[--g.start[v]] = u;
    }
    return tree_distance_detail::solve<true>(n, g);
}

#endif

/**
 * @brief Frequency Table of Tree Distance
 */
