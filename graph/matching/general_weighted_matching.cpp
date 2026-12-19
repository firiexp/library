#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_WEIGHTED_MATCHING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_WEIGHTED_MATCHING_CPP

template<class Cost = long long>
class GeneralWeightedMatching {
    static_assert(numeric_limits<Cost>::is_integer && numeric_limits<Cost>::is_signed
                  && numeric_limits<Cost>::digits <= 127);
    using Wide = __uint128_t;
    enum Label { unseen, outer, inner };

    struct Edge {
        int from = 0, to = 0;
        Cost weight = 0;
    };

    int n, nodes;
    vector<vector<Edge>> edge;
    vector<vector<int>> cycle;
    vector<int> top, enclosing, mate, parent, best;
    vector<Wide> dual;
    vector<Label> label;
    vector<int> queue;

    Wide slack(const Edge &e) const {
        return dual[e.from] + dual[e.to] - 2 * Wide(e.weight);
    }

    void consider(int u, int b) {
        if (!best[b] || slack(edge[u][b]) < slack(edge[best[b]][b])) best[b] = u;
    }

    void rebuild_best(int b) {
        best[b] = 0;
        for (int u = 1; u <= n; ++u) {
            if (top[u] != b && label[top[u]] == outer && edge[u][b].weight) consider(u, b);
        }
    }

    void enqueue(int b) {
        if (b <= n) queue.push_back(b);
        else for (int child : cycle[b]) enqueue(child);
    }

    void set_top(int b, int root) {
        top[b] = root;
        for (int child : cycle[b]) set_top(child, root);
    }

    int child_at(int b, int vertex) const {
        while (enclosing[vertex] != b) vertex = enclosing[vertex];
        return vertex;
    }

    int orient_cycle(int b, int entry) {
        auto &c = cycle[b];
        int i = find(c.begin(), c.end(), entry) - c.begin();
        if (i % 2 == 0) return i;
        reverse(c.begin() + 1, c.end());
        return int(c.size()) - i;
    }

    void set_mate(int b, int other) {
        Edge e = edge[b][other];
        mate[b] = e.to;
        if (b <= n) return;
        int entry = child_at(b, e.from);
        int i = orient_cycle(b, entry);
        auto &c = cycle[b];
        for (int j = 0; j < i; j += 2) {
            set_mate(c[j], c[j + 1]);
            set_mate(c[j + 1], c[j]);
        }
        set_mate(entry, other);
        rotate(c.begin(), c.begin() + i, c.end());
    }

    void augment(int b, int other) {
        while (true) {
            int previous = top[mate[b]];
            set_mate(b, other);
            if (!previous) return;
            b = top[parent[previous]];
            set_mate(previous, b);
            other = previous;
        }
    }

    int predecessor(int b) const {
        return top[parent[top[mate[b]]]];
    }

    int common_base(int a, int b) const {
        vector<char> seen(nodes + 1);
        for (; a; a = predecessor(a)) seen[a] = true;
        while (b && !seen[b]) b = predecessor(b);
        return b;
    }

    void contract(int a, int base, int b) {
        int flower = n + 1;
        while (flower <= nodes && top[flower]) ++flower;
        nodes = max(nodes, flower);
        auto &c = cycle[flower];
        c = {base};
        auto append_path = [&](int x) {
            while (x != base) {
                c.push_back(x);
                int y = top[mate[x]];
                c.push_back(y);
                enqueue(y);
                x = top[parent[y]];
            }
        };
        append_path(a);
        reverse(c.begin() + 1, c.end());
        append_path(b);

        for (int child : c) enclosing[child] = flower;
        set_top(flower, flower);
        mate[flower] = mate[base];
        dual[flower] = 0;
        label[flower] = outer;
        for (int x = 1; x <= nodes; ++x) {
            Edge chosen;
            if (top[x] && top[x] != flower) {
                for (int child : c) {
                    Edge candidate = edge[child][x];
                    if (candidate.weight && (!chosen.weight || slack(candidate) < slack(chosen))) {
                        chosen = candidate;
                    }
                }
            }
            edge[flower][x] = chosen;
            edge[x][flower] = {chosen.to, chosen.from, chosen.weight};
        }
        rebuild_best(flower);
    }

    void expand(int b) {
        int entry = child_at(b, edge[b][parent[b]].from);
        int i = orient_cycle(b, entry);
        auto &c = cycle[b];
        for (int child : c) {
            set_top(child, child);
            enclosing[child] = 0;
        }
        for (int j = 0; j < i; j += 2) {
            int x = c[j], y = c[j + 1];
            parent[x] = edge[y][x].from;
            label[x] = inner;
            label[y] = outer;
            rebuild_best(y);
            enqueue(y);
        }
        label[entry] = inner;
        parent[entry] = parent[b];
        for (int j = i + 1; j < int(c.size()); ++j) {
            label[c[j]] = unseen;
            rebuild_best(c[j]);
        }
        top[b] = 0;
    }

    bool visit(const Edge &e) {
        int a = top[e.from], b = top[e.to];
        if (label[b] == unseen) {
            parent[b] = e.from;
            label[b] = inner;
            int m = top[mate[b]];
            label[m] = outer;
            best[m] = 0;
            enqueue(m);
        } else if (label[b] == outer) {
            int base = common_base(a, b);
            if (base) contract(a, base, b);
            else {
                augment(a, b);
                augment(b, a);
                return true;
            }
        }
        return false;
    }

    bool find_augmentation() {
        fill(label.begin(), label.end(), unseen);
        fill(best.begin(), best.end(), 0);
        queue.clear();
        for (int b = 1; b <= nodes; ++b) {
            if (top[b] == b && !mate[b]) {
                label[b] = outer;
                enqueue(b);
            }
        }
        if (queue.empty()) return false;
        int free_vertex = 1;
        while (mate[free_vertex]) ++free_vertex;

        size_t head = 0;
        while (true) {
            while (head < queue.size()) {
                int u = queue[head++];
                for (int v = 1; v <= n; ++v) {
                    const Edge &e = edge[u][v];
                    if (!e.weight || top[u] == top[v] || label[top[v]] == inner) continue;
                    if (slack(e) == 0) {
                        if (visit(e)) return true;
                    } else {
                        consider(u, top[v]);
                    }
                }
            }
            Wide step = dual[free_vertex];
            for (int b = 1; b <= nodes; ++b) {
                if (top[b] != b) continue;
                if (label[b] == inner) {
                    if (b > n) step = min(step, dual[b] / 2);
                } else if (best[b]) {
                    Wide gap = slack(edge[best[b]][b]);
                    step = min(step, label[b] == outer ? gap / 2 : gap);
                }
            }
            if (step == dual[free_vertex]) return false;
            for (int u = 1; u <= n; ++u) {
                if (label[top[u]] == outer) dual[u] -= step;
                if (label[top[u]] == inner) dual[u] += step;
            }
            for (int b = n + 1; b <= nodes; ++b) {
                if (top[b] != b) continue;
                if (label[b] == outer) dual[b] += 2 * step;
                if (label[b] == inner) dual[b] -= 2 * step;
            }
            for (int b = 1; b <= nodes; ++b) {
                int u = best[b];
                if (top[b] != b || !u || top[u] == b || label[b] == inner) continue;
                if (slack(edge[u][b]) == 0 && visit(edge[u][b])) return true;
            }
            for (int b = n + 1; b <= nodes; ++b) {
                if (top[b] == b && label[b] == inner && dual[b] == 0) expand(b);
            }
        }
    }

    explicit GeneralWeightedMatching(int n)
        : n(n), nodes(n), edge(2 * n + 1, vector<Edge>(2 * n + 1)), cycle(edge.size()),
          top(edge.size()), enclosing(edge.size()), mate(edge.size()), parent(edge.size()),
          best(edge.size()), dual(edge.size()), label(edge.size()) {
        for (int u = 1; u <= n; ++u) top[u] = u;
    }

    pair<Cost, vector<pair<int, int>>> run(const vector<tuple<int, int, Cost>> &edges) {
        Cost largest = 0;
        for (auto [u, v, w] : edges) {
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            if (w <= 0) continue;
            ++u;
            ++v;
            edge[u][v] = {u, v, w};
            edge[v][u] = {v, u, w};
            largest = max(largest, w);
        }
        fill(dual.begin() + 1, dual.begin() + n + 1, largest);
        while (find_augmentation()) {}
        Cost total = 0;
        vector<pair<int, int>> pairs;
        for (int u = 1; u <= n; ++u) {
            int v = mate[u];
            if (u < v) {
                total += edge[u][v].weight;
                pairs.emplace_back(u - 1, v - 1);
            }
        }
        return {total, move(pairs)};
    }

public:
    static pair<Cost, vector<pair<int, int>>> solve(int n, const vector<tuple<int, int, Cost>> &edges) {
        assert(0 <= n && n <= (numeric_limits<int>::max() - 1) / 2);
        return GeneralWeightedMatching(n).run(edges);
    }
};

#endif

/**
 * @brief 一般グラフの最大重みマッチング
 */
