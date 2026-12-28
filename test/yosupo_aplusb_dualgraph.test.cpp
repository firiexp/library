#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/basic/fastio.cpp"
#include "../geometry/polygon/dualgraph.cpp"

inline void check(const Polygon &points, const vector<pair<int, int>> &edges) {
    int n = points.size(), m = edges.size();
    DualGraph dual(points);
    for (auto [u, v] : edges) dual.add_edge(u, v);
    vector<vector<int>> previous;
    vector<vector<pair<double, double>>> previous_faces;
    for (int build = 0; build < 2; ++build) {
        dual.build();
        int active = 0;
        for (int u = 0; u < n; ++u) {
            const auto &adj = dual.G_[u];
            active += !adj.empty();
            auto angle_to = [&](int v) {
                long double x = points[v].x, y = points[v].y;
                return std::atan2(y - points[u].y, x - points[u].x);
            };
            for (int j = 0; j < (int)adj.size(); ++j) {
                const auto &e = adj[j];
                assert(e.nxt == (j + 1) % (int)adj.size());
                assert(dual.G_[e.to][e.rev].to == u);
                assert(dual.G_[e.to][e.rev].id == e.id);
                const auto &back = dual.G_[e.to][e.rev];
                assert(back.rev == j);
                assert(dual.G_[e.to][back.nxt].id2 == e.id2);
                if (j) assert(angle_to(adj[j - 1].to) <= angle_to(e.to));
            }
        }
        int components = 0;
        {
            vector<int> vis(n);
            for (int u = 0; u < n; ++u) if (!dual.G_[u].empty() && !vis[u]) {
                ++components;
                vector<int> st{u};
                vis[u] = 1;
                while (!st.empty()) {
                    int x = st.back();
                    st.pop_back();
                    for (const auto &e : dual.G_[x]) if (!vis[e.to]) {
                        vis[e.to] = 1;
                        st.push_back(e.to);
                    }
                }
            }
        }
        assert(int(dual.A.size()) == (m ? m - active + 2 * components : 0));
        if (dual.A.size() > 1 && components == 1) {
            int outer = 0;
            for (const auto &face : dual.A) {
                double a = area(face);
                assert(a > 0 || a < 0);
                outer += a > 0;
            }
            assert(outer == 1);
        }
        assert(dual.G.size() == dual.A.size());
        int boundary_size = 0;
        for (const auto &face : dual.A) boundary_size += face.size();
        assert(boundary_size == 2 * m);
        vector<vector<int>> sides(m);
        for (const auto &neighbors : dual.G_) for (const auto &e : neighbors) {
            assert(1 <= e.id2 && e.id2 <= (int)dual.A.size());
            sides[e.id].push_back(e.id2 - 1);
        }
        vector<vector<int>> expected(dual.A.size());
        for (int id = 0; id < m; ++id) {
            assert(sides[id].size() == 2);
            vector<vector<int>> g(n);
            for (int j = 0; j < m; ++j) if (j != id) {
                auto [u, v] = edges[j];
                g[u].push_back(v);
                g[v].push_back(u);
            }
            vector<int> seen(n), order{edges[id].first};
            seen[order[0]] = 1;
            for (int i = 0; i < (int)order.size(); ++i) for (int v : g[order[i]]) if (!seen[v]) {
                seen[v] = 1;
                order.push_back(v);
            }
            bool bridge = !seen[edges[id].second];
            assert((sides[id][0] == sides[id][1]) == bridge);
            expected[sides[id][0]].push_back(sides[id][1]);
            expected[sides[id][1]].push_back(sides[id][0]);
        }
        for (int f = 0; f < (int)expected.size(); ++f) {
            sort(expected[f].begin(), expected[f].end());
            auto actual = dual.G[f];
            sort(actual.begin(), actual.end());
            assert(actual == expected[f]);
        }
        if (build) assert(dual.G == previous);
        previous = dual.G;
        vector<vector<pair<double, double>>> faces;
        for (const auto &face : dual.A) {
            faces.emplace_back();
            for (Point p : face) faces.back().emplace_back(p.x, p.y);
        }
        if (build) assert(faces == previous_faces);
        previous_faces = faces;
    }
}

inline void rebuild() {
    DualGraph dual({});
    dual.build();
    assert(dual.G.empty() && dual.A.empty());
    dual.add_point({0, 0});
    dual.add_point({2, 0});
    dual.add_point({2, 2});
    dual.build();
    assert(dual.G.empty() && dual.A.empty());
    dual.add_edge(0, 2);
    dual.add_edge(2, 1);
    dual.build();
    assert(dual.A.size() == 1 && dual.A[0].size() == 4);
    assert(dual.G[0] == vector<int>(4, 0));
    dual.add_edge(1, 0);
    dual.build();
    assert(dual.A.size() == 2);
    assert(area(dual.A[0]) == 2 && area(dual.A[1]) == -2);
    dual.add_point({0, 2});
    dual.add_edge(0, 3);
    dual.add_edge(3, 2);
    dual.build();
    assert(dual.A.size() == 3 && dual.G.size() == 3);
    vector<double> areas;
    for (auto &face : dual.A) areas.push_back(area(face));
    sort(areas.begin(), areas.end());
    assert((areas == vector<double>{-2, -2, 4}));
}

inline void close_angles() {
    mt19937 rng(157);
    for (int n : {2, 3, 15, 16, 31, 32, 64, 100}) {
        for (int power : {-950, 0, 900}) {
            Polygon points{Point(0, 0)};
            vector<int> order(n);
            iota(order.begin(), order.end(), 1);
            shuffle(order.begin(), order.end(), rng);
            for (int i = 1; i <= n; ++i) {
                double x = (1LL << 50) + i;
                points.emplace_back(std::ldexp(x, power), std::ldexp(x + 1, power));
            }
            DualGraph dual(points);
            for (int j : order) dual.add_edge(0, j);
            dual.build();
            for (int i = 0; i < n; ++i) assert(dual.G_[0][i].to == n - i);
        }
    }
}

inline void translated_fans() {
    double tiny = numeric_limits<double>::denorm_min();
    for (int n : {3, 4, 31, 32, 33, 89, 512}) {
        for (double unit : {tiny, 1.0, std::ldexp(1.0, 900)}) {
            for (int slope : {0, 1}) {
                double h = std::ldexp(1.0, 1000);
                Polygon points{Point(-h, slope ? -h : 0)};
                for (int i = 1; i <= n; ++i) points.emplace_back(2 * i * unit, slope ? i * unit : unit);
                DualGraph dual(points);
                for (int i = 1; i <= n; ++i) {
                    dual.add_edge(0, i);
                    if (i > 1) dual.add_edge(i - 1, i);
                }
                for (int t = 0; t < 2; ++t) {
                    dual.build();
                    assert(int(dual.A.size()) == n && int(dual.G.size()) == n);
                    int triangles = 0;
                    for (int i = 0; i < n; ++i) {
                        assert(dual.G_[0][i].to == n - i);
                        assert(dual.A[i].size() == dual.G[i].size());
                        if (dual.A[i].size() == 3) ++triangles;
                        else assert(int(dual.A[i].size()) == n + 1);
                    }
                    assert(triangles == n - 1);
                }
            }
        }
    }
}

inline void self_check() {
    check({}, {});
    check({{2, 3}, {1, 0}}, {});
    check({{2, 3}, {1, 0}, {3, 0}}, {{1, 2}});
    for (double z : {0.0, -0.0}) {
        check({{0, 0}, {-1, z}, {0, -1}, {1, z}, {0, 1}},
              {{0, 2}, {0, 4}, {0, 3}, {0, 1}});
    }
    double hi = numeric_limits<double>::max(), lo = numeric_limits<double>::denorm_min();
    check({{-hi, 0}, {hi, lo}, {hi, 0}, {hi, -lo}, {hi, 1}, {0, 2}, {-hi, -1}},
          {{0, 1}, {0, 4}, {0, 6}, {0, 5}, {0, 2}, {0, 3}});
    check({{0, 0}, {lo, lo}, {-lo, lo}, {lo, -lo}, {-lo, -lo}},
          {{0, 1}, {0, 3}, {0, 2}, {0, 4}});
    check({Point(0, 0), Point(1, 0), Point(-1, 0)}, {{0, 1}, {0, 2}});
    check({Point(0, 0), Point(1, 0), Point(-1, 0), Point(0, 1), Point(0, -1)},
          {{0, 1}, {0, 2}, {0, 3}, {0, 4}});
    check({Point(0, 0), Point(2, 0), Point(0, 2)}, {{0, 1}, {1, 2}, {2, 0}});
    check({Point(0, 0), Point(2, 0), Point(0, 2), Point(-1, 0)},
          {{0, 1}, {1, 2}, {2, 0}, {0, 3}});
    check({Point(0, 0), Point(1, 0), Point(5, 0), Point(6, 0)},
          {{0, 1}, {2, 3}});
    check({Point(0, 0), Point(2, 0), Point(0, 2), Point(10, 0), Point(12, 0), Point(10, 2)},
          {{0, 1}, {1, 2}, {2, 0}, {3, 4}, {4, 5}, {5, 3}});
    check({Point(0, 0), Point(2, 0), Point(0, 2), Point(5, 5), Point(10, 0), Point(11, 0)},
          {{0, 1}, {1, 2}, {2, 0}, {4, 5}});
    mt19937 rng(15);
    for (int degree : {3, 14, 15, 16, 17, 31, 32, 33, 64}) {
        Polygon points{Point(0, 0)};
        vector<pair<int, int>> spokes, wheel;
        for (int i = 0; i < degree; ++i) {
            double angle = 2 * pi * i / degree;
            points.emplace_back(cos(angle), sin(angle));
            spokes.emplace_back(0, i + 1);
        }
        wheel = spokes;
        for (int i = 0; i < degree; ++i) wheel.emplace_back(i + 1, (i + 1) % degree + 1);
        for (int repeat = 0; repeat < 8; ++repeat) {
            shuffle(spokes.begin(), spokes.end(), rng);
            shuffle(wheel.begin(), wheel.end(), rng);
            check(points, spokes);
            check(points, wheel);
        }
    }
    for (int h = 1; h <= 6; ++h) for (int w = 1; w <= 6; ++w) {
        if (h * w < 2) continue;
        Polygon points;
        vector<pair<int, int>> edges;
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            int v = y * w + x;
            points.emplace_back(x, y);
            if (x) edges.emplace_back(v - 1, v);
            if (y && (x == 0 || rng() % 2)) edges.emplace_back(v - w, v);
            if (x && y && rng() % 2) edges.emplace_back(v - w - 1, v);
        }
        check(points, edges);
    }
}

inline void separate_triangles() {
    DualGraph dual({});
    constexpr int count = 2048;
    for (int i = 0; i < count; ++i) {
        double x = 3 * i;
        dual.add_point({x, 0});
        dual.add_point({x + 1, 0});
        dual.add_point({x, 1});
        for (int j = 0; j < 3; ++j) dual.add_edge(3 * i + j, 3 * i + (j + 1) % 3);
    }
    for (int k = 0; k < 2; ++k) {
        dual.build();
        assert(dual.A.size() == 2 * count && dual.G.size() == dual.A.size());
        size_t reserved = 0;
        for (int i = 0; i < 2 * count; ++i) {
            reserved += dual.A[i].capacity();
            assert(dual.A[i].size() == 3);
            assert(dual.G[i] == vector<int>(3, i ^ 1));
            assert(abs(area(dual.A[i])) == 0.5);
        }
        assert(reserved <= 64 * count);
    }
}

int main() {
    self_check();
    separate_triangles();
    rebuild();
    close_angles();
    translated_fans();
}
