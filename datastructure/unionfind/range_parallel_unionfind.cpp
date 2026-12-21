#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_RANGE_PARALLEL_UNIONFIND_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_UNIONFIND_RANGE_PARALLEL_UNIONFIND_CPP

class RangeParallelUnionFind {
    static constexpr int shift = 2;
    static constexpr int fanout = 1 << shift;
    vector<int> vertices;
    vector<vector<int>> parent;
    vector<unsigned char> levels;
    int n, components, block = 1, blocks_left;
    int period = 0, left = 0, right = 0, scans_left = n;

    bool covered(int a, int b, int k) {
        if (!period || (b - a) % period != 0) {
            period = gcd(period, b - a);
            left = a;
            right = a + period;
        }
        return left <= a && b + k <= right;
    }

    void extend(int k) {
        int budget = min(scans_left, k), previous = right - left;
        while (budget && left && same(left - 1, left - 1 + period)) {
            --left;
            --budget;
        }
        while (budget && right < n && same(right, right - period)) {
            ++right;
            --budget;
        }
        scans_left -= right - left - previous;
    }

    int choose_level(int k) {
        if (k / fanout >= block) {
            if (blocks_left <= 0) {
                if (parent.empty()) {
                    int height = 0;
                    for (int width = n; width >= fanout; width /= fanout) ++height;
                    parent.reserve(height);
                }
                block *= fanout;
                levels.resize(block, parent.size());
                parent.emplace_back(n - block + 1, -1);
                blocks_left = n / 8;
                scans_left = n;
            }
            blocks_left -= int(unsigned(k) >> (parent.size() * shift));
        }
        return k < block ? levels[k] : (int)parent.size();
    }

    static int leader(vector<int> &p, int v) {
        while (p[v] >= 0) {
            int u = p[v];
            if (p[u] < 0) return u;
            p[v] = p[u];
            v = p[v];
        }
        return v;
    }

    template<class F>
    int merge(int level, int a, int b, F &on_merge) {
        auto &p = level ? parent[level - 1] : vertices;
        a = leader(p, a);
        b = leader(p, b);
        if (a == b) return a;
        if (p[a] > p[b]) swap(a, b);
        if (!level) {
            on_merge(a, b);
            --components;
        }
        p[a] += p[b];
        p[b] = a;
        if (level) {
            int step = 1 << ((level - 1) * shift);
            for (int i = 0; i < fanout; ++i)
                merge(level - 1, a + i * step, b + i * step, on_merge);
        }
        return a;
    }

public:
    struct MergeResult {
        int keep, absorbed;
        explicit operator bool() const { return absorbed != -1; }
    };

    explicit RangeParallelUnionFind(int n) : n(n), components(n), blocks_left(n / 8) {
        assert(n >= 0);
        vertices.assign(n, -1);
    }

    int root(int v) {
        assert(0 <= v && v < n);
        return leader(vertices, v);
    }

    bool same(int a, int b) { return root(a) == root(b); }
    int size(int v) { return -vertices[root(v)]; }
    int count() const { return components; }

    MergeResult unite(int a, int b) {
        assert(0 <= a && a < n && 0 <= b && b < n);
        int absorbed = -1;
        auto record = [&](int, int v) { absorbed = v; };
        int keep = merge(0, a, b, record);
        return {keep, absorbed};
    }

    template<class F>
    int unite_range(int a, int b, int k, F on_merge) {
        assert(0 <= k && k <= n && 0 <= a && a <= n - k && 0 <= b && b <= n - k);
        if (!k || a == b || components == 1) return 0;
        int before = components;
        if (k < fanout) {
            for (int i = 0; i < k; ++i) merge(0, a + i, b + i, on_merge);
            return before - components;
        }
        if (a > b) swap(a, b);
        if (covered(a, b, k)) return 0;
        int level = choose_level(k);
        int width = 1 << (level * shift);
        int i = 0;
        while (i <= k - width && components > 1) {
            merge(level, a + i, b + i, on_merge);
            i += width;
        }
        if (i < k && components > 1) merge(level, a + k - width, b + k - width, on_merge);
        if (components > 1) {
            if (b - a == period && a == left) right = max(right, b + k);
            extend(k);
        }
        return before - components;
    }

    int unite_range(int a, int b, int k) {
        return unite_range(a, b, k, [](int, int) {});
    }
};

#endif

/**
 * @brief 区間を併合する Union-Find
 */
