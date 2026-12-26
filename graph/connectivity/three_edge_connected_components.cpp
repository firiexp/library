#ifndef FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_THREE_EDGE_CONNECTED_COMPONENTS_CPP
#define FIRIEXP_LIBRARY_GRAPH_CONNECTIVITY_THREE_EDGE_CONNECTED_COMPONENTS_CPP

#include "../internal/block_list.cpp"
#include "../internal/csr.cpp"

struct ThreeEdgeConnectedComponents {
    graph_detail::BlockList<int> groups;
    vector<int> id;
};

namespace three_edge_detail {
inline int number_components(vector<int>& id) {
    int n = id.size();
    int count = 0;
    for (int v = 0; v < n; ++v) {
        if (id[v] < 0) continue;
        int x = v;
        while (id[x] >= 0 && id[x] != x) x = id[x];
        int label = id[x] < 0 ? id[x] : -(++count);
        for (int u = v; id[u] >= 0;) {
            int parent = id[u];
            id[u] = label;
            u = parent;
        }
    }
    for (int& x : id) x = -1 - x;
    return count;
}

inline int decompose(int n, const vector<pair<int, int>>& edges, vector<int>& id) {
    graph_detail::CSR<graph_detail::CSRKind::undirected> adj(n, edges);
    int branching = 0;
    for (int v = 0; v < n && branching < 2; ++v) {
        if (adj.start[v + 1] - adj.start[v] >= 3) ++branching;
    }
    if (branching < 2) {
        for (int v = 0; v < n; ++v) id[v] = v;
        return n;
    }
    vector<int> in(n, -1), end(n), low(n, n), path(n, -1), degree(n);
    struct Frame {
        int vertex, skip_parent, next;
    };
    vector<Frame> stack;
    stack.reserve(min(size_t(n), edges.size()));
    int visited = 0;
    auto enter = [&](int v, int parent) {
        in[v] = visited++;
        id[v] = v;
        degree[v] = adj.start[v + 1] - adj.start[v];
        return Frame{v, parent, adj.start[v]};
    };
    auto absorb = [&](int v, int u) {
        id[u] = v;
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
        Frame frame = enter(root, -1);
        for (;;) {
            int v = frame.vertex;
            if (frame.next == adj.start[v + 1]) {
                end[v] = visited;
                if (stack.empty()) break;
                frame = stack.back();
                stack.pop_back();
                int p = frame.vertex;
                if (degree[v] == 1) --degree[p];
                else keep_lower_path(p, degree[v] == 2 ? path[v] : v, low[v]);
                continue;
            }
            int u = adj.elist[frame.next++];
            if (u == frame.skip_parent) {
                frame.skip_parent = -1;
            } else if (u == v) {
                --degree[v];
            } else if (in[u] == -1) {
                stack.push_back(frame);
                frame = enter(u, v);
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
    return number_components(id);
}

inline int merge_forests(int n, const vector<pair<int, int>>& edges, vector<int>& id) {
    struct Parents {
        int up[3] = {-1, -1, -1};
    };
    vector<Parents> parent(n);
    auto shallow_root = [&](int v, int i) {
        int u = parent[v].up[i];
        if (u < 0) return v;
        int r = parent[u].up[i];
        if (r < 0) return u;
        parent[v].up[i] = r;
        return parent[r].up[i] < 0 ? r : -1;
    };
    int components[3] = {n, n, n};
    for (auto [u, v] : edges) {
        if (u == v) continue;
        int a = shallow_root(u, 2), b = shallow_root(v, 2);
        if (a == b || a < 0 || b < 0) continue;
        for (int i = 0; i < 3; ++i) {
            if (components[i] == 1) continue;
            int x = i == 2 ? a : shallow_root(u, i), y = i == 2 ? b : shallow_root(v, i);
            if (x < 0 || y < 0) break;
            if (x == y) continue;
            if (parent[x].up[i] > parent[y].up[i]) swap(x, y);
            parent[x].up[i] += parent[y].up[i];
            parent[y].up[i] = x;
            --components[i];
            break;
        }
        if (components[2] == 1) {
            fill(id.begin(), id.end(), 0);
            return 1;
        }
    }
    for (int v = 0; v < n; ++v) id[v] = parent[v].up[2] < 0 ? v : parent[v].up[2];
    return number_components(id);
}

inline int dense(int n, const vector<pair<int, int>>& edges, vector<int>& id) {
    int count = merge_forests(n, edges, id);
    if (count == 1) return 1;
    vector<pair<int, int>> reduced;
    auto contract = [&] {
        vector<int> label(count);
        count = decompose(count, reduced, label);
        for (int& v : id) v = label[v];
        return label;
    };
    for (auto [u, v] : edges) {
        if (id[u] == id[v]) continue;
        reduced.emplace_back(id[u], id[v]);
        if (reduced.size() < 4ULL * n) continue;
        auto label = contract();
        if (count == 1) return 1;
        int keep = 0;
        for (auto [a, b] : reduced) {
            if (label[a] != label[b]) reduced[keep++] = {label[a], label[b]};
        }
        reduced.resize(keep);
    }
    if (!reduced.empty()) contract();
    return count;
}
}

inline ThreeEdgeConnectedComponents three_edge_connected_components(int n, const vector<pair<int, int>>& edges) {
    ThreeEdgeConnectedComponents result;
    auto& [groups, id] = result;
    id.resize(n);
    if (edges.size() < 3) {
        groups.ends.resize(n);
        for (int v = 0; v < n; ++v) {
            id[v] = v;
            groups.ends[v] = v + 1;
        }
        groups.data = id;
        return result;
    }
    int count = edges.size() <= 3ULL * n ? three_edge_detail::decompose(n, edges, id)
                                        : three_edge_detail::dense(n, edges, id);
    groups.ends.resize(count);
    for (int c : id) ++groups.ends[c];
    groups.allocate();
    for (int v = 0; v < n; ++v) groups.data[groups.ends[id[v]]++] = v;
    return result;
}

#endif

/**
 * @brief 三辺連結成分分解
 */
