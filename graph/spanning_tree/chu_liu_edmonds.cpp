#ifndef FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_CHU_LIU_EDMONDS_CPP
#define FIRIEXP_LIBRARY_GRAPH_SPANNING_TREE_CHU_LIU_EDMONDS_CPP

#include "../../datastructure/unionfind/unionfind.cpp"

template<class T>
struct ChuLiuEdmonds {
    struct Edge {
        int from, to;
        T cost;
    };

    struct Result {
        bool exists;
        T cost;
        vector<int> parent;
        vector<int> edge_id;
    };

    int n, root;
    vector<Edge> edges;

    explicit ChuLiuEdmonds(int n, int root) : n(n), root(root) {
        assert(0 <= root && root < n);
    }

    int add_edge(int from, int to, T cost) {
        assert(0 <= from && from < n && 0 <= to && to < n);
        edges.push_back({from, to, cost});
        return (int)edges.size() - 1;
    }

    Result solve() const {
        vector<int> best(n, -1);
        for (int i = 0; i < (int)edges.size(); ++i) {
            const auto &e = edges[i];
            if (e.to == root || e.from == e.to) continue;
            int &id = best[e.to];
            if (id < 0 || e.cost < edges[id].cost) id = i;
        }
        vector<int> parent(n);
        parent[root] = root;
        for (int v = 0; v < n; ++v) {
            if (v == root) continue;
            if (best[v] < 0) return {false, T(0), {}, {}};
            parent[v] = edges[best[v]].from;
        }
        vector<int> seen(n, -1);
        seen[root] = root;
        for (int s = 0; s < n; ++s) {
            if (seen[s] >= 0) continue;
            int v = s;
            while (seen[v] < 0) {
                seen[v] = s;
                v = parent[v];
            }
            if (seen[v] == s) {
                if (!contract(best, parent, seen)) return {false, T(0), {}, {}};
                for (int u = 0; u < n; ++u) if (u != root) parent[u] = edges[best[u]].from;
                break;
            }
        }
#ifdef __SIZEOF_INT128__
        using Sum = conditional_t<is_integral_v<T> && sizeof(T) <= 8, __int128,
                    conditional_t<is_same_v<T, __int128>, unsigned __int128, T>>;
#else
        using Sum = T;
#endif
        Sum total = T(0);
        for (int v = 0; v < n; ++v) if (v != root) total += edges[best[v]].cost;
#ifdef __SIZEOF_INT128__
        if constexpr (is_integral_v<T> && sizeof(T) <= 8) assert(Sum(T(total)) == total);
#endif
        return {true, T(total), std::move(parent), std::move(best)};
    }

private:
#ifdef __SIZEOF_INT128__
    using Key = conditional_t<is_integral_v<T> && sizeof(T) <= 8, unsigned long long,
                conditional_t<is_same_v<T, __int128>, unsigned __int128, T>>;
#else
    using Key = conditional_t<is_integral_v<T> && sizeof(T) <= 8, unsigned long long, T>;
#endif
    struct Node {
        Key delta;
        int edge, child, next;
    };

    bool contract(vector<int> &best, vector<int> &choice, vector<int> &seen) const {
        vector<int> first(n, -1), prev_edge(edges.size());
        for (int i = 0; i < (int)edges.size(); ++i) {
            int v = edges[i].to;
            if (v == root || i == best[v] || edges[i].from == v) continue;
            prev_edge[i] = first[v];
            first[v] = i;
        }
        vector<Node> nodes;
        nodes.reserve(edges.size() - (n - 1));
        vector<int> heap(n, -1);
        auto meld = [&](int a, int b) {
            if (a < 0) return b;
            if (b < 0) return a;
            if (nodes[b].delta < nodes[a].delta) swap(a, b);
            nodes[b].delta -= nodes[a].delta;
            nodes[b].next = nodes[a].child;
            nodes[a].child = b;
            return a;
        };
        UnionFind uf(n);
        vector<int> outer(n, -1), pending;
        vector<pair<int, Key>> lists;

        auto take_min = [&](int v) {
            int h = -1;
            for (int u : pending) {
                for (int i = first[u]; i >= 0; i = prev_edge[i]) {
                    if (uf.root(edges[i].from) == v) continue;
                    Key delta = Key(edges[i].cost);
                    delta -= Key(edges[best[u]].cost);
                    nodes.push_back({delta, i, -1, -1});
                    h = meld(h, (int)nodes.size() - 1);
                }
            }
            while (!lists.empty()) {
                auto [i, d] = lists.back();
                lists.pop_back();
                int a = -1, list = -1;
                while (i >= 0) {
                    auto &x = nodes[i];
                    int next = x.next;
                    x.delta += d;
                    if (uf.root(edges[x.edge].from) == v) {
                        if (x.child >= 0) lists.emplace_back(x.child, x.delta);
                    } else if (a < 0) {
                        a = i;
                    } else {
                        int b = meld(a, i);
                        nodes[b].next = list;
                        list = b;
                        a = -1;
                    }
                    i = next;
                }
                while (list >= 0) {
                    int next = nodes[list].next;
                    a = meld(list, a);
                    list = next;
                }
                h = meld(h, a);
            }
            return h;
        };

        for (int v = 0; v < n; ++v) choice[v] = v;
        fill(seen.begin(), seen.end(), -1);
        seen[root] = root;
        auto source = [&](int v) { return uf.root(edges[best[choice[v]]].from); };
        for (int s = 0; s < n; ++s) {
            if (seen[s] >= 0) continue;
            int v = s;
            while (true) {
                seen[v] = s;
                int p = source(v);
                if (seen[p] != s) {
                    if (seen[p] >= 0) break;
                    v = p;
                    continue;
                }
                pending.clear();
                p = v;
                do {
                    int i = choice[p];
                    outer[i] = best.size();
                    if (i < n) pending.push_back(i);
                    else if (heap[p] >= 0) lists.emplace_back(heap[p], 0);
                    if (p != v) v = uf.unite(v, p).keep;
                    p = uf.root(edges[best[i]].from);
                } while (p != v);
                int h = take_min(v);
                if (h < 0) return false;
                choice[v] = best.size();
                best.push_back(nodes[h].edge);
                outer.push_back(-1);
                heap[v] = nodes[h].child;
            }
        }

        for (int i = (int)best.size() - 1; i >= n; --i) {
            if (best[i] < 0) continue;
            int v = edges[best[i]].to;
            for (int j = outer[v]; j != i; j = outer[j]) best[j] = -1;
            best[v] = best[i];
        }
        best.resize(n);
        return true;
    }
};

#endif

/**
 * @brief 最小全域有向木(Chu-Liu/Edmonds)
 */
