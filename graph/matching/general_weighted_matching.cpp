#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_WEIGHTED_MATCHING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_WEIGHTED_MATCHING_CPP

namespace general_weighted_matching_detail {
template<class Cost, class Wide>
class Solver {
    enum Label : unsigned char { unseen, outer, inner };

    struct Edge {
        int from = 0, to = 0;
        Wide weight = 0;
    };

    int n, nodes;
    vector<Wide> weight;
    vector<vector<Edge>> blossom;
    vector<vector<int>> cycle;
    vector<int> top, enclosing, mate, parent, best;
    vector<Wide> dual, gap, limit;
    vector<Label> label;
    vector<int> queue, favorite, free_vertices, events;
    vector<vector<int>> neighbors;

    static size_t cells(int n) {
        size_t width = size_t(n) + 1;
        assert(width <= vector<Wide>().max_size() / width);
        return width * width;
    }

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
        return dual[e.from] + dual[e.to] - 2 * e.weight;
    }

    void consider(int u, int b, Wide value) {
        assert(label[top[u]] == outer && b == top[b] && top[u] != b);
        if (!best[b] || value < gap[b]) {
            best[b] = u;
            gap[b] = value;
        }
    }

    void rebuild_best(int b) {
        best[b] = 0;
        for (int u = 1; u <= n; ++u) {
            if (label[top[u]] != outer) continue;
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
        if (b <= n) limit[b] = 0;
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
        assert(flower < int(top.size()));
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
        best[flower] = 0;
        for (int x = 1; x <= nodes; ++x) {
            Edge chosen;
            if (top[x] && top[x] != flower) {
                Wide value = 0;
                for (int child : c) {
                    Edge candidate = edge(child, x);
                    if (!candidate.weight) continue;
                    Wide d = slack(candidate);
                    if (!chosen.weight || d < value) {
                        value = d;
                        chosen = candidate;
                    }
                }
                if (chosen.weight && x <= n && label[top[x]] == outer) consider(x, flower, value);
            }
            blossom[flower][x] = chosen;
            if (x > n) blossom[x][flower] = {chosen.to, chosen.from, chosen.weight};
        }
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
            best[y] = 0;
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
        fill(limit.begin(), limit.end(), 0);
        queue.clear();
        free_vertices.clear();
        int free_vertex = 0;
        for (int b = 1; b <= nodes; ++b) {
            if (top[b] == b && !mate[b]) {
                label[b] = outer;
                if (b > n) enqueue(b);
                else free_vertices.push_back(b);
            }
        }
        if (!free_vertices.empty()) {
            free_vertex = free_vertices.front();
            auto seed = [&](int v) {
                int &u = favorite[v];
                const Wide *row = weight.data() + index(v, 0);
                if (u < 0) return;
                if (!u || mate[u] || top[u] != u) {
                    u = 0;
                    Wide w = 0;
                    for (int x : free_vertices) {
                        if (w < row[x]) {
                            w = row[x];
                            u = x;
                        }
                    }
                    if (!u) {
                        u = -1;
                        return;
                    }
                }
                limit[v] = 2 * row[u];
                consider(u, top[v], dual[u] + dual[v] - limit[v]);
            };
            for (int v : free_vertices) {
                seed(v);
                if (best[v] && !gap[v]) {
                    mate[v] = best[v];
                    mate[best[v]] = v;
                    return true;
                }
            }
            for (int v = 1; v <= n; ++v) {
                if (mate[v] || top[v] != v) seed(v);
            }
        } else {
            if (queue.empty()) return false;
            free_vertex = 1;
            while (mate[free_vertex]) ++free_vertex;
        }

        size_t head = 0;
        while (true) {
            while (head < queue.size()) {
                int u = queue[head++];
                assert(label[top[u]] == outer && dual[u] >= dual[free_vertex]);
                Wide extra = dual[u] - dual[free_vertex];
                const Wide *row = weight.data() + index(u, 0);
                auto scan = [&](int v) {
                    Wide w = 2 * row[v];
                    if (w <= extra + limit[v]) return false;
                    int b = top[v];
                    if (top[u] == b || label[b] == inner) return false;
                    Wide value = dual[u] + dual[v] - w;
                    if (!value) {
                        if (visit({u, v, row[v]})) return true;
                    } else {
                        limit[v] = w - extra;
                        consider(u, b, value);
                    }
                    return false;
                };
                if (neighbors.empty()) {
                    for (int v = 1; v <= n; ++v) if (scan(v)) return true;
                } else {
                    for (int v : neighbors[u]) if (scan(v)) return true;
                }
            }
            events.clear();
            Wide step = dual[free_vertex];
            for (int b = 1; b <= nodes; ++b) {
                if (top[b] != b) continue;
                Wide d;
                if (label[b] == inner) {
                    if (b <= n) continue;
                    d = dual[b] / 2;
                } else {
                    if (!best[b]) continue;
                    assert(label[b] != outer || gap[b] % 2 == 0);
                    d = label[b] == outer ? gap[b] / 2 : gap[b];
                }
                if (d < step) {
                    step = d;
                    events.clear();
                }
                if (d == step) events.push_back(b);
            }
            if (step == dual[free_vertex]) return false;
            assert(!events.empty());
            if (step) {
                for (int u = 1; u <= n; ++u) {
                    Label type = label[top[u]];
                    if (type == outer) dual[u] -= step;
                    if (type == inner) dual[u] += step;
                    if (type != inner && best[u] && top[u] == u) {
                        gap[u] -= type == outer ? 2 * step : step;
                    }
                }
                for (int b = n + 1; b <= nodes; ++b) {
                    if (top[b] != b) continue;
                    if (label[b] == outer) dual[b] += 2 * step;
                    if (label[b] == inner) dual[b] -= 2 * step;
                    if (label[b] != inner && best[b]) gap[b] -= label[b] == outer ? 2 * step : step;
                }
            }
            for (int b : events) {
                int u = best[b];
                if (top[b] != b) continue;
                if (label[b] == inner) {
                    if (b > n && dual[b] == 0) expand(b);
                } else if (u && !gap[b] && top[u] != b && visit(edge(u, b))) {
                    return true;
                }
            }
        }
    }

public:
    explicit Solver(int n)
        : n(n), nodes(n), weight(cells(n)), blossom(n + n / 2 + 1), cycle(blossom.size()),
          top(blossom.size()), enclosing(blossom.size()), mate(blossom.size()), parent(blossom.size()),
          best(blossom.size()), dual(blossom.size()), gap(blossom.size()), limit(n + 1),
          label(blossom.size()), favorite(n + 1) {
        for (int u = 1; u <= n; ++u) top[u] = u;
    }

    pair<Cost, vector<pair<int, int>>> run(const vector<tuple<int, int, Cost>> &edges) {
        Cost largest = 0;
        if (edges.size() < size_t(n) * n / 48) neighbors.resize(n + 1);
        for (auto [u, v, w] : edges) {
            assert(0 <= u && u < n && 0 <= v && v < n && u != v);
            if (w <= 0) continue;
            ++u;
            ++v;
            weight[index(u, v)] = weight[index(v, u)] = w;
            largest = max(largest, w);
            if (!neighbors.empty()) {
                neighbors[u].push_back(v);
                neighbors[v].push_back(u);
            }
        }
        if (!largest) return {};
        for (auto [u, v, w] : edges) {
            if (w == largest && !mate[u + 1] && !mate[v + 1]) {
                mate[u + 1] = v + 1;
                mate[v + 1] = u + 1;
            }
        }
        fill(dual.begin() + 1, dual.begin() + n + 1, largest);
        while (find_augmentation()) {}
        Cost total = 0;
        vector<pair<int, int>> pairs;
        for (int u = 1; u <= n; ++u) {
            int v = mate[u];
            if (u < v) {
                assert(mate[v] == u && numeric_limits<Cost>::max() - total >= Cost(weight[index(u, v)]));
                total += weight[index(u, v)];
                pairs.emplace_back(u - 1, v - 1);
            }
        }
        return {total, std::move(pairs)};
    }
};
}

template<class Cost = long long>
struct GeneralWeightedMatching {
    static pair<Cost, vector<pair<int, int>>> solve(int n, const vector<tuple<int, int, Cost>> &edges) {
        assert(0 <= n && n <= (numeric_limits<int>::max() - 1) / 2);
        using general_weighted_matching_detail::Solver;
#if defined(__SIZEOF_INT128__)
        using Full = conditional_t<(numeric_limits<Cost>::digits >= numeric_limits<unsigned long long>::digits),
                                   __uint128_t, unsigned long long>;
#else
        using Full = unsigned long long;
#endif
        static_assert(numeric_limits<Cost>::is_bounded && numeric_limits<Cost>::is_integer
                      && numeric_limits<Cost>::is_signed
                      && numeric_limits<Cost>::digits < numeric_limits<Full>::digits);
        if constexpr (numeric_limits<Cost>::digits < numeric_limits<unsigned>::digits) {
            return Solver<Cost, unsigned>(n).run(edges);
        } else {
            if (none_of(edges.begin(), edges.end(), [](const auto &e) {
                return get<2>(e) > Cost(numeric_limits<unsigned>::max() / 4);
            })) return Solver<Cost, unsigned>(n).run(edges);
            return Solver<Cost, Full>(n).run(edges);
        }
    }
};

#endif

/**
 * @brief 一般グラフの最大重みマッチング
 */
