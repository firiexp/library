#include "../../math/convolution/integer_convolution.cpp"

vector<long long> frequency_table_of_tree_distance(const vector<vector<int>> &g) {
    int n = (int)g.size();
    if (n == 0) return {};

    vector<int> sz(n);
    vector<char> used(n, 0);
    vector<long long> ordered(n);

    auto dfs_size = [&](auto &&self, int v, int p) -> int {
        sz[v] = 1;
        for (auto &&to : g[v]) {
            if (to == p || used[to]) continue;
            sz[v] += self(self, to, v);
        }
        return sz[v];
    };

    auto find_centroid = [&](auto &&self, int v, int p, int half) -> int {
        for (auto &&to : g[v]) {
            if (to == p || used[to]) continue;
            if (sz[to] > half) return self(self, to, v, half);
        }
        return v;
    };

    auto collect = [&](auto &&self, int v, int p, int d, vector<unsigned int> &cnt) -> void {
        if ((int)cnt.size() <= d) cnt.resize(d + 1);
        ++cnt[d];
        for (auto &&to : g[v]) {
            if (to == p || used[to]) continue;
            self(self, to, v, d + 1, cnt);
        }
    };

    auto add_square = [&](const vector<unsigned int> &cnt, int sign) {
        if (cnt.size() == 1) {
            ordered[2] += sign * (1LL * cnt[0] * cnt[0]);
            return;
        }
        auto add = [&](const auto &conv) {
            int lim = min(n - 2, (int)conv.size());
            for (int d = 0; d < lim; ++d) ordered[d + 2] += sign * (long long)conv[d];
        };
        long long len = cnt.size();
        if (len * len <= ArbitraryConvolution::internal::SQUARE_U64_NAIVE_THRESHOLD) {
            return add(ArbitraryConvolution::square_u64(cnt));
        }
        unsigned long long sum = 0;
        unsigned int peak = 0;
        for (unsigned int count : cnt) {
            sum += count;
            peak = max(peak, count);
        }
        unsigned long long bound = sum * peak;
        constexpr unsigned long long mod1 = BoundedConvolution::NTT1::MODV;
        constexpr unsigned long long mod2 = BoundedConvolution::NTT2::MODV;
        if (bound < mod1 && len <= (1 << 22)) {
            return add(BoundedConvolution::internal::ntt1().square(cnt));
        }
        if (bound < mod1 * mod2 && len <= (1 << 20)) {
            return add(BoundedConvolution::square_u64(cnt));
        }
        add(ArbitraryConvolution::square_u64(cnt));
    };

    auto solve = [&](auto &&self, int start) -> void {
        int size = dfs_size(dfs_size, start, -1);
        if (size <= 2) {
            if (size == 2) ordered[1] += 2;
            return;
        }
        int centroid = find_centroid(find_centroid, start, -1, size / 2);
        used[centroid] = 1;

        vector<unsigned int> total;
        for (auto &&to : g[centroid]) {
            if (used[to]) continue;
            vector<unsigned int> cnt;
            collect(collect, to, centroid, 0, cnt);
            add_square(cnt, -1);
            if (total.size() < cnt.size()) total.resize(cnt.size());
            for (int d = 0; d < (int)cnt.size(); ++d) total[d] += cnt[d];
        }
        add_square(total, 1);
        for (int d = 0; d < (int)total.size(); ++d) ordered[d + 1] += 2LL * total[d];

        for (auto &&to : g[centroid]) {
            if (!used[to]) self(self, to);
        }
    };

    solve(solve, 0);

    vector<long long> ans(n);
    for (int d = 1; d < n; ++d) {
        assert(ordered[d] % 2 == 0);
        ans[d] = ordered[d] / 2;
    }
    return ans;
}

/**
 * @brief Frequency Table of Tree Distance
 */
