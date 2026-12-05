#ifndef FIRIEXP_LIBRARY_GRAPH_LOWLINK_CPP
#define FIRIEXP_LIBRARY_GRAPH_LOWLINK_CPP

class LowLink {
    struct CSR {
        vector<int> start, elist;

        CSR() = default;

        CSR(int n, const vector<pair<int, int>> &edges) : start(n + 1), elist(edges.size() * 2) {
            for (auto &&[u, v] : edges) {
                ++start[u + 1];
                ++start[v + 1];
            }
            for (int i = 0; i < n; ++i) start[i + 1] += start[i];
            auto counter = start;
            for (int id = 0; id < (int)edges.size(); ++id) {
                auto &&[u, v] = edges[id];
                elist[counter[u]++] = id;
                elist[counter[v]++] = id;
            }
        }
    };

    int n = 0;
    int other(int id, int v) const {
        return edges[id].first ^ edges[id].second ^ v;
    }

    void sort_bridges(CSR &G) {
        int b = (int)bridge.size();
        if (b <= 1) return;
        int lg = 32 - __builtin_clz((unsigned)(b - 1));
        if (1LL * b * lg <= n) {
            sort(bridge.begin(), bridge.end());
            return;
        }
        fill(G.start.begin(), G.start.end(), 0);
        for (auto [u, v] : bridge) ++G.start[v + 1];
        for (int i = 0; i < n; ++i) G.start[i + 1] += G.start[i];
        for (auto [u, v] : bridge) {
            int p = G.start[v]++;
            G.elist[2 * p] = u;
            G.elist[2 * p + 1] = v;
        }
        fill(G.start.begin(), G.start.end(), 0);
        for (int i = 0; i < b; ++i) ++G.start[G.elist[2 * i] + 1];
        for (int i = 0; i < n; ++i) G.start[i + 1] += G.start[i];
        for (int i = 0; i < b; ++i) {
            int u = G.elist[2 * i], v = G.elist[2 * i + 1];
            bridge[G.start[u]++] = {u, v};
        }
    }
public:
    vector<int> ord, low, par, articulation;
    vector<pair<int, int>> bridge;
    vector<pair<int, int>> edges;
    vector<char> cut;
    LowLink() = default;
    explicit LowLink(int n): n(n), ord(n, -1), low(n), par(n, -1), cut(n){}

    void add_edge(int u, int v){
        if(u == v) return;
        edges.emplace_back(u, v);
    }

    void build(){
        CSR G(n, edges);
        int pos = 0;
        fill(ord.begin(), ord.end(), -1);
        fill(par.begin(), par.end(), -1);
        fill(cut.begin(), cut.end(), 0);
        articulation.clear();
        bridge.clear();
        struct Frame {
            int vertex, parent_edge, next;
        };
        vector<Frame> stack;
        for (int root = 0; root < n; ++root) {
            if (ord[root] != -1) continue;
            int children = 0;
            ord[root] = low[root] = pos++;
            stack.push_back({root, -1, G.start[root]});
            while (!stack.empty()) {
                auto &frame = stack.back();
                int v = frame.vertex;
                if (frame.next == G.start[v + 1]) {
                    stack.pop_back();
                    int p = par[v];
                    if (p == -1) continue;
                    low[p] = min(low[p], low[v]);
                    if (p != root && ord[p] <= low[v]) cut[p] = 1;
                    if (ord[p] < low[v]) bridge.emplace_back(min(p, v), max(p, v));
                    continue;
                }
                int edge = G.elist[frame.next++];
                if (edge == frame.parent_edge) continue;
                int u = other(edge, v);
                if (ord[u] != -1) {
                    low[v] = min(low[v], ord[u]);
                    continue;
                }
                if (v == root) ++children;
                par[u] = v;
                ord[u] = low[u] = pos++;
                stack.push_back({u, edge, G.start[u]});
            }
            cut[root] = children > 1;
        }
        for (int i = 0; i < n; ++i) {
            if(cut[i]) articulation.emplace_back(i);
        }
        sort_bridges(G);
    }

    bool is_bridge(int i, int j) const {
        if(ord[i] > ord[j]) swap(i, j);
        return ord[i] < low[j];
    }
};

#endif

/**
 * @brief LowLink
 */
