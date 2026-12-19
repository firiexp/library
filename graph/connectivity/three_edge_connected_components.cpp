#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_THREE_EDGE_CONNECTED_COMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_THREE_EDGE_CONNECTED_COMPONENTS_CPP

struct ThreeEdgeConnectedComponents {
    vector<vector<int>> groups;
    vector<int> id;
};

ThreeEdgeConnectedComponents three_edge_connected_components(int n, const vector<pair<int, int>> &edges) {
    vector<vector<int>> adj(n);
    for (auto [u, v] : edges) {
        if (u == v) continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    vector<int> order, in(n, -1), end(n), low(n, n);
    vector<int> path(n, -1), absorbed_by(n, -1);
    vector<long long> degree(n);
    struct Frame {
        int vertex, skip_parent;
        size_t next;
    };
    vector<Frame> stack;
    auto enter = [&](int v, int parent) {
        in[v] = order.size();
        order.push_back(v);
        degree[v] = adj[v].size();
        stack.push_back({v, parent, 0});
    };
    auto absorb = [&](int v, int u) {
        absorbed_by[u] = v;
        degree[v] += degree[u] - 2;
        return path[u];
    };
    auto keep_lower_path = [&](int v, int head, int lowpoint) {
        if (lowpoint < low[v]) {
            low[v] = lowpoint;
            swap(path[v], head);
        }
        while (head != -1) head = absorb(v, head);
    };

    for (int root = 0; root < n; ++root) {
        if (in[root] != -1) continue;
        enter(root, -1);
        while (!stack.empty()) {
            auto &frame = stack.back();
            int v = frame.vertex;
            if (frame.next == adj[v].size()) {
                end[v] = order.size();
                stack.pop_back();
                if (stack.empty()) break;
                int p = stack.back().vertex;
                if (degree[v] == 1) --degree[p];
                else keep_lower_path(p, degree[v] == 2 ? path[v] : v, low[v]);
                continue;
            }
            int u = adj[v][frame.next++];
            if (u == frame.skip_parent) {
                frame.skip_parent = -1;
            } else if (in[u] == -1) {
                enter(u, v);
            } else if (in[u] < in[v]) {
                keep_lower_path(v, -1, in[u]);
            } else {
                degree[v] -= 2;
                int head = path[v];
                while (head != -1 && in[head] <= in[u] && in[u] < end[head]) {
                    head = absorb(v, head);
                }
                path[v] = head;
            }
        }
    }

    ThreeEdgeConnectedComponents result;
    result.id.resize(n);
    for (int v : order) {
        if (absorbed_by[v] == -1) {
            result.id[v] = result.groups.size();
            result.groups.emplace_back();
        } else {
            result.id[v] = result.id[absorbed_by[v]];
        }
        result.groups[result.id[v]].push_back(v);
    }
    return result;
}

#endif

/**
 * @brief 三辺連結成分分解
 */
