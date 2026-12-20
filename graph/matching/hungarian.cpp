#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_HUNGARIAN_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_HUNGARIAN_CPP

template<class T, bool Minimize = true>
tuple<T, vector<int>, vector<T>, vector<T>> hungarian(const vector<vector<T>> &cost) {
    int n = cost.size();
    if (n == 0) return {T(0), {}, {}, {}};
    int m = cost[0].size();
    assert(n <= m);
    for (int i = 0; i < n; ++i) assert((int)cost[i].size() == m);

    auto solve = [&](auto zero) -> tuple<T, vector<int>, vector<T>, vector<T>> {
        using Wide = decltype(zero);
        vector<int> p(m + 1), way(m + 1), columns(m);
        vector<Wide> u(n + 1), v(m + 1), minv(m + 1);

        for (int i = 1; i <= n; ++i) {
            int j0 = 1;
            Wide distance = 0;
            for (int j = 1; j <= m; ++j) {
                Wide value = cost[i - 1][j - 1];
                Wide cur = (Minimize ? value : -value) - v[j];
                minv[j] = cur;
                if (j == 1 || cur < distance) {
                    j0 = j;
                    distance = cur;
                }
            }
            if (p[j0] != 0) {
                for (int j = j0 + 1; j <= m; ++j) {
                    if (minv[j] == distance && p[j] == 0) {
                        j0 = j;
                        break;
                    }
                }
            }
            int count = m, pos = j0 - 1;
            if (p[j0] != 0) {
                for (int j = 0; j < m; ++j) columns[j] = j + 1;
                fill(way.begin(), way.end(), 0);
            } else {
                way[j0] = 0;
            }
            while (p[j0] != 0) {
                swap(columns[pos], columns[--count]);
                int i0 = p[j0];
                Wide offset = minv[j0] - u[i0];
                for (int k = 0; k < count; ++k) {
                    int j = columns[k];
                    Wide value = cost[i0 - 1][j - 1];
                    Wide cur = (Minimize ? value : -value) + offset - v[j];
                    if (cur < minv[j]) {
                        minv[j] = cur;
                        way[j] = j0;
                    }
                    if (k == 0 || minv[j] < distance) {
                        distance = minv[j];
                        pos = k;
                    }
                }
                j0 = columns[pos];
            }
            u[i] = minv[j0];
            v[0] -= minv[j0];
            p[0] = i;
            for (int k = count; k < m; ++k) {
                int j = columns[k];
                Wide delta = minv[j0] - minv[j];
                u[p[j]] += delta;
                v[j] -= delta;
            }
            while (j0 != 0) {
                int j1 = way[j0];
                p[j0] = p[j1];
                j0 = j1;
            }
        }

        vector<int> match(n, -1);
        for (int j = 1; j <= m; ++j) {
            if (p[j] != 0) match[p[j] - 1] = j - 1;
        }

        vector<T> row(n), col(m);
        for (int i = 0; i < n; ++i) row[i] = T(Minimize ? u[i + 1] : -u[i + 1]);
        for (int j = 0; j < m; ++j) col[j] = T(Minimize ? v[j + 1] : -v[j + 1]);
        T ans = T(Minimize ? -v[0] : v[0]);
        return {ans, std::move(match), std::move(row), std::move(col)};
    };
    if constexpr (is_integral<T>::value) {
        long long limit = numeric_limits<long long>::max() / (8LL * (n + 1LL));
        unsigned long long magnitude = 0;
        for (const auto &row : cost) for (T value : row) {
            long long x = value;
            magnitude |= (unsigned long long)(x < 0 ? ~x : x);
        }
        if (magnitude < (unsigned long long)limit) return solve(0LL);
        return solve(__int128(0));
    } else {
        return solve(T(0));
    }
}

#endif

/**
 * @brief ハンガリアン法(Hungarian Algorithm)
 */
