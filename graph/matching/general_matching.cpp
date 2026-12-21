#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_MATCHING_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_GENERAL_MATCHING_CPP

class GeneralMatching {
    int n;
    vector<pair<int, int>> edges;
    vector<int> start, elist, match, q;
    static constexpr int unseen = -1, exhausted = -2;

    struct Label {
        int prev = unseen, bridge = -1, seen = -1;
        int dsu = -1, base = -1;
    };
    vector<Label> label;
    vector<pair<int, int>> path;

    void build_graph() {
        start.assign(n + 1, 0);
        elist.assign(edges.size() * 2, 0);
        for (auto &&[u, v] : edges) {
            ++start[u + 1];
            ++start[v + 1];
        }
        for (int i = 0; i < n; ++i) start[i + 1] += start[i];
        auto counter = start;
        for (auto &&[u, v] : edges) {
            elist[counter[u]++] = v;
            elist[counter[v]++] = u;
        }
    }

    int find(int x) {
        int &p = label[x].dsu;
        if (p < 0) return x;
        return p = find(p);
    }

    int base(int x) {
        return label[find(x)].base;
    }

    void join(int b, int v) {
        int x = find(b), y = find(v);
        if (x == y) return;
        if (label[x].dsu > label[y].dsu) swap(x, y);
        label[x].dsu += label[y].dsu;
        label[y].dsu = x;
        label[x].base = b;
    }

    void enqueue(int v, int prev, int bridge = -1) {
        label[v] = {prev, bridge, -1, -1, v};
        q.push_back(v);
    }

    int lca(int x, int y, int id) {
        while (true) {
            if (x >= 0) {
                if (label[x].seen == id) return x;
                label[x].seen = id;
                x = match[x] < 0 ? -1 : base(label[x].prev);
            }
            swap(x, y);
        }
    }

    void contract(int v, int to, int b) {
        for (int x = base(v); x != b; x = base(label[x].prev)) {
            int u = match[x];
            enqueue(u, v, to);
            join(b, x);
            join(b, u);
        }
    }

    void augment(int v, int to) {
        match[to] = v;
        path.emplace_back(v, to);
        while (!path.empty()) {
            auto [x, y] = path.back();
            path.pop_back();
            int u = match[x];
            match[x] = y;
            if (u < 0 || match[u] != x) continue;
            int a = label[x].prev, b = label[x].bridge;
            if (b < 0) {
                match[u] = a;
                path.emplace_back(a, u);
            } else {
                path.emplace_back(b, a);
                path.emplace_back(a, b);
            }
        }
    }

    bool find_path(int root) {
        q.clear();
        enqueue(root, root);
        for (int i = 0; i < (int)q.size(); ++i) {
            int v = q[i];
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (label[to].prev >= 0) {
                    int x = base(v), y = base(to);
                    if (x == y) continue;
                    int b = lca(x, y, ei);
                    contract(v, to, b);
                    contract(to, v, b);
                } else if (label[to].prev == unseen) {
                    int u = match[to];
                    if (u == -1) {
                        augment(v, to);
                        return true;
                    }
                    if (label[u].prev == unseen) enqueue(u, v);
                }
            }
        }
        return false;
    }

public:
    explicit GeneralMatching(int n) : n(n), match(n, -1) {}

    void add_edge(int u, int v) {
        assert(0 <= u && u < n && 0 <= v && v < n);
        if (u == v) return;
        edges.emplace_back(u, v);
    }

    int max_matching() {
        build_graph();
        int res = 0;
        for (int v = 0; v < n; ++v) {
            if (match[v] != -1) continue;
            for (int ei = start[v]; ei < start[v + 1]; ++ei) {
                int to = elist[ei];
                if (match[to] != -1) continue;
                match[v] = to;
                match[to] = v;
                ++res;
                break;
            }
        }
        if (res == n / 2) return res;
        label.resize(n);
        q.reserve(n);
        for (int i = 0; i < n && res < n / 2; ++i) {
            if (match[i] != -1) continue;
            bool found = find_path(i);
            res += found;
            for (int v : q) label[v].prev = found ? unseen : exhausted;
        }
        return res;
    }

    const vector<int>& get_match() const {
        return match;
    }

    vector<pair<int, int>> get_pairs() const {
        vector<pair<int, int>> res;
        for (int i = 0; i < n; ++i) {
            if (match[i] == -1 || i > match[i]) continue;
            res.emplace_back(i, match[i]);
        }
        return res;
    }
};

#endif

/**
 * @brief 一般グラフ最大マッチング(General Matching)
 */
