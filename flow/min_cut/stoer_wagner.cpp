#ifndef FIRIEXP_LIBRARY_FLOW_MIN_CUT_STOER_WAGNER_CPP
#define FIRIEXP_LIBRARY_FLOW_MIN_CUT_STOER_WAGNER_CPP

template<class T>
pair<T, vector<int>> stoer_wagner(vector<vector<T>> graph) {
    int n = graph.size();
    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    vector<int> tail = order, link(n, -1);
    for (int u = 0; u < n; ++u) {
        assert(int(graph[u].size()) == n);
        for (int v = 0; v < u; ++v)
            assert(graph[u][v] >= T{} && graph[u][v] == graph[v][u]);
    }

    auto append = [&](vector<int> &side, int v) {
        for (; v != -1; v = link[v]) side.push_back(v);
    };
    pair<T, vector<int>> best{};
    vector<T> connection(n);
    for (int count = n; count >= 2;) {
        fill(connection.begin(), connection.end(), T{});
        for (int i = 1; i < count; ++i) {
            int prev = order[i - 1], next = i;
            for (int j = i; j < count; ++j) {
                int v = order[j];
                connection[v] += graph[prev][v];
                if (connection[v] > connection[order[next]]) next = j;
            }
            if (connection[order[next]] == T{}) {
                vector<int> side;
                for (int k = 0; k < i; ++k) append(side, order[k]);
                return {T{}, std::move(side)};
            }
            swap(order[i], order[next]);
        }

        int last = order[count - 1];
        if (best.second.empty() || connection[last] < best.first) {
            best.first = connection[last];
            best.second.clear();
            append(best.second, last);
        }
        for (int i = count - 2; i > 0; --i) {
            int s = order[i - 1], t = order[i];
            T &bound = connection[t];
            for (int j = i + 1; j < count && bound < best.first; ++j) {
                int v = order[j];
                bound += min(graph[s][v], graph[t][v]);
            }
            if (bound < best.first) break;
        }
        for (int i = count - 1; i > 0; --i) {
            int s = order[i - 1], t = order[i];
            if (connection[t] < best.first) continue;
            order[i] = order[--count];
            for (int j = 0; j < count; ++j) {
                int v = order[j];
                if (v == s) continue;
                graph[s][v] += graph[t][v];
                graph[v][s] = graph[s][v];
            }
            link[tail[s]] = t;
            tail[s] = tail[t];
        }
    }
    return best;
}

#endif

/**
 * @brief 無向グラフの全域最小カット(Stoer–Wagner法)
 */
