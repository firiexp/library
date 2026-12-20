#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_WEIGHTED_MATCHING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_WEIGHTED_MATCHING_CPP

namespace general_weighted_matching_detail {
template<class Cost, class Wide>
class Solver {
    static_assert(numeric_limits<Cost>::is_integer && numeric_limits<Cost>::is_signed
                  && numeric_limits<Cost>::digits <= 127);
    enum Label { unseen, outer, inner };

    struct Edge {
        int from = 0, to = 0;
        Cost weight = 0;
    };

    int n, nodes;
    vector<Cost> weight;
    vector<vector<Edge>> blossom;
    vector<vector<int>> cycle;
    vector<int> top, enclosing, mate, parent, best;
    vector<Wide> dual, gap;
    vector<Label> label;
    vector<int> queue;

    size_t index(int u, int v) const {
        return size_t(u) * (n + 1) + v;
    }

    Edge edge(int u, int v) const {
        if (u > n) return blossom[u][v];
        if (v <= n) return {u, v, weight[index(u, v)]};
        const Edge &e = blossom[v][u];
        return {e.to, e.from, e.weight};
    }

    Wide slack(const Edge &e) const {
        return dual[e.from] + dual[e.to] - 2 * Wide(e.weight);
    }

    void consider(int u, int b, Wide value) {
        if (!best[b] || value < gap[b]) {
            best[b] = u;
            gap[b] = value;
        }
    }

    void rebuild_best(int b) {
        best[b] = 0;
        for (int u = 1; u <= n; ++u) {
            if (top[u] == b || label[top[u]] != outer) continue;
            Edge e = edge(u, b);
            if (e.weight) consider(u, b, slack(e));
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
        Edge e = edge(b, other);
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
        if (blossom[flower].empty()) blossom[flower].resize(top.size());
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
                    Edge candidate = edge(child, x);
                    if (candidate.weight && (!chosen.weight || slack(candidate) < slack(chosen))) {
                        chosen = candidate;
                    }
                }
            }
            blossom[flower][x] = chosen;
            if (x > n) blossom[x][flower] = {chosen.to, chosen.from, chosen.weight};
        }
        rebuild_best(flower);
    }

    void expand(int b) {
        int entry = child_at(b, edge(b, parent[b]).from);
        int i = orient_cycle(b, entry);
        auto &c = cycle[b];
        for (int child : c) {
            set_top(child, child);
            enclosing[child] = 0;
        }
        for (int j = 0; j < i; j += 2) {
            int x = c[j], y = c[j + 1];
            parent[x] = edge(y, x).from;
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
                    Cost w = weight[index(u, v)];
                    int b = top[v];
                    if (!w || top[u] == b || label[b] == inner) continue;
                    Wide value = dual[u] + dual[v] - 2 * Wide(w);
                    if (!value) {
                        if (visit({u, v, w})) return true;
                    } else {
                        consider(u, b, v == b ? value : slack(edge(u, b)));
                    }
                }
            }
            Wide step = dual[free_vertex];
            for (int b = 1; b <= nodes; ++b) {
                if (top[b] != b) continue;
                if (label[b] == inner) {
                    if (b > n) step = min(step, dual[b] / 2);
                } else if (best[b]) {
                    step = min(step, label[b] == outer ? gap[b] / 2 : gap[b]);
                }
            }
            if (step == dual[free_vertex]) return false;
            for (int u = 1; u <= n; ++u) {
                if (label[top[u]] == outer) dual[u] -= step;
                if (label[top[u]] == inner) dual[u] += step;
            }
            for (int b = 1; b <= nodes; ++b) {
                if (top[b] != b) continue;
                if (best[b] && label[b] != inner) gap[b] -= label[b] == outer ? 2 * step : step;
                if (b <= n) continue;
                if (label[b] == outer) dual[b] += 2 * step;
                if (label[b] == inner) dual[b] -= 2 * step;
            }
            for (int b = 1; b <= nodes; ++b) {
                int u = best[b];
                if (top[b] != b || !u || top[u] == b || label[b] == inner) continue;
                if (!gap[b] && visit(edge(u, b))) return true;
            }
            for (int b = n + 1; b <= nodes; ++b) {
                if (top[b] == b && label[b] == inner && dual[b] == 0) expand(b);
            }
        }
    }

public:
    explicit Solver(int n)
        : n(n), nodes(n), weight(size_t(n + 1) * (n + 1)), blossom(n + n / 2 + 1), cycle(blossom.size()),
          top(blossom.size()), enclosing(blossom.size()), mate(blossom.size()), parent(blossom.size()),
          best(blossom.size()), dual(blossom.size()), gap(blossom.size()), label(blossom.size()) {
        for (int u = 1; u <= n; ++u) top[u] = u;
    }

    pair<Cost, vector<pair<int, int>>> run(const vector<tuple<int, int, Cost>> &edges) {
        Cost largest = 0;
        for (auto [u, v, w] : edges) {
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            if (w <= 0) continue;
            ++u;
            ++v;
            weight[index(u, v)] = weight[index(v, u)] = w;
            largest = max(largest, w);
        }
        fill(dual.begin() + 1, dual.begin() + n + 1, largest);
        while (find_augmentation()) {}
        Cost total = 0;
        vector<pair<int, int>> pairs;
        for (int u = 1; u <= n; ++u) {
            int v = mate[u];
            if (u < v) {
                total += weight[index(u, v)];
                pairs.emplace_back(u - 1, v - 1);
            }
        }
        return {total, move(pairs)};
    }
};
}

template<class Cost = long long>
struct GeneralWeightedMatching {
    static pair<Cost, vector<pair<int, int>>> solve(int n, const vector<tuple<int, int, Cost>> &edges) {
        assert(0 <= n && n <= (numeric_limits<int>::max() - 1) / 2);
        using general_weighted_matching_detail::Solver;
        if constexpr (sizeof(Cost) <= 8) {
            for (const auto &e : edges) {
                if (get<2>(e) > numeric_limits<long long>::max() / 2)
                    return Solver<Cost, __uint128_t>(n).run(edges);
            }
            return Solver<Cost, unsigned long long>(n).run(edges);
        } else {
            return Solver<Cost, __uint128_t>(n).run(edges);
        }
    }
};

#endif

/**
 * @brief 一般グラフの最大重みマッチング
 */
