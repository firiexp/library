#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

#include "../geometry/point_set/euclidean_mst.cpp"

#ifdef __SIZEOF_INT128__
inline bool strictly_inside_circle(IntPoint a, IntPoint b, IntPoint c, IntPoint p) {
    a -= p;
    b -= p;
    c -= p;
    auto norm = [](IntPoint u) { return __int128(u.x) * u.x + __int128(u.y) * u.y; };
    auto cross = [](IntPoint u, IntPoint v) { return __int128(u.x) * v.y - __int128(u.y) * v.x; };
    return norm(a) * cross(b, c) + norm(b) * cross(c, a) + norm(c) * cross(a, b) > 0;
}
#endif

inline void check_triangulation(const vector<IntPoint> &p) {
    auto mesh = delaunay_triangulation(p);
    auto graph = delaunay_triangulation(p, false);
    assert(graph.representative == mesh.representative);
    assert(graph.edges == mesh.edges);
    assert(graph.triangles.empty());
    vector<int> ids;
    int n = p.size();
    assert((int)mesh.representative.size() == n);
    for (int i = 0; i < n; ++i) {
        int first = find(p.begin(), p.end(), p[i]) - p.begin();
        assert(mesh.representative[i] == first);
        if (i == first) ids.push_back(i);
    }
    auto valid = [&](int i) { return 0 <= i && i < n && mesh.representative[i] == i; };
    auto sign = [](long long x) { return (x > 0) - (x < 0); };
    auto side = [&](int a, int b, int c) { return sign(cross_ll(p[a], p[b], p[c])); };
    set<pair<int, int>> edges;
    for (auto [a, b] : mesh.edges) {
        assert(valid(a) && valid(b) && a < b);
        for (int c : ids) {
            if (side(a, b, c) == 0) {
                assert(!(min(p[a], p[b]) < p[c] && p[c] < max(p[a], p[b])));
            }
        }
        for (auto [c, d] : edges) {
            assert(side(a, b, c) * side(a, b, d) >= 0 || side(c, d, a) * side(c, d, b) >= 0);
        }
        edges.emplace(a, b);
    }
    assert(edges.size() == mesh.edges.size());
    sort(ids.begin(), ids.end(), [&](int a, int b) { return p[a] < p[b]; });
    if (ids.size() < 3 || all_of(ids.begin(), ids.end(), [&](int i) {
        return side(ids[0], ids[1], i) == 0;
    })) {
        assert(mesh.triangles.empty());
        set<pair<int, int>> chain;
        for (int i = 1; i < (int)ids.size(); ++i) chain.insert(minmax(ids[i - 1], ids[i]));
        assert(edges == chain);
        return;
    }

    map<pair<int, int>, int> incidence;
    set<array<int, 3>> faces;
    for (auto tri : mesh.triangles) {
        auto [a, b, c] = tri;
        assert(valid(a) && valid(b) && valid(c) && side(a, b, c) == 1);
#ifdef __SIZEOF_INT128__
        for (int i : ids) assert(!strictly_inside_circle(p[a], p[b], p[c], p[i]));
#endif
        for (int i = 0; i < 3; ++i) ++incidence[minmax(tri[i], tri[(i + 1) % 3])];
        sort(tri.begin(), tri.end());
        faces.insert(tri);
    }
    assert(faces.size() == mesh.triangles.size());
    assert(incidence.size() == edges.size());
    size_t boundary = 0;
    for (auto [a, b] : edges) {
        bool left = false, right = false;
        for (int c : ids) {
            left |= side(a, b, c) > 0;
            right |= side(a, b, c) < 0;
        }
        int count = left + right;
        assert(incidence.at({a, b}) == count);
        boundary += count == 1;
    }
    assert(faces.size() == 2 * ids.size() - boundary - 2);
}

inline void check_tree(const vector<IntPoint> &p) {
    int n = p.size();
#ifdef __SIZEOF_INT128__
    using U = unsigned __int128;
    using D = pair<int, U>;
    auto distance = [&](int a, int b) {
        auto square = [](long long x, long long y) {
            U d = x >= y ? U(__int128(x) - y) : U(__int128(y) - x);
            return d * d;
        };
        U x = square(p[a].x, p[b].x), y = square(p[a].y, p[b].y);
        return D(x + y < x, x + y);
    };
    D inf(2, 0);
#else
    using D = long long;
    auto distance = [&](int a, int b) {
        auto v = p[a] - p[b];
        return v.x * v.x + v.y * v.y;
    };
    D inf = numeric_limits<D>::max();
#endif
    auto tree = euclidean_mst(p);
    assert((int)tree.size() == max(0, n - 1));
    if (n == 0) return;
    vector<vector<int>> graph(n);
    vector<D> actual, expected;
    for (auto [a, b] : tree) {
        assert(0 <= a && a < b && b < n);
        graph[a].push_back(b);
        graph[b].push_back(a);
        actual.push_back(distance(a, b));
    }
    for (int i = 0; i < n; ++i) {
        int first = find(p.begin(), p.end(), p[i]) - p.begin();
        if (first != i) assert(find(graph[i].begin(), graph[i].end(), first) != graph[i].end());
    }
    vector<int> reached = {0};
    vector<bool> seen(n);
    seen[0] = true;
    for (int i = 0; i < (int)reached.size(); ++i) {
        for (int v : graph[reached[i]]) {
            if (!seen[v]) {
                seen[v] = true;
                reached.push_back(v);
            }
        }
    }
    assert((int)reached.size() == n);
    vector<D> best(n, inf);
    best[0] = D{};
    fill(seen.begin(), seen.end(), false);
    for (int i = 0; i < n; ++i) {
        int v = -1;
        for (int j = 0; j < n; ++j) {
            if (!seen[j] && (v < 0 || best[j] < best[v])) v = j;
        }
        seen[v] = true;
        if (i) expected.push_back(best[v]);
        for (int j = 0; j < n; ++j) best[j] = min(best[j], distance(v, j));
    }
    sort(actual.begin(), actual.end());
    sort(expected.begin(), expected.end());
    assert(actual == expected);
}

inline void check(const vector<IntPoint> &points) {
    check_triangulation(points);
    check_tree(points);
}

int main() {
    mt19937 rng(574);
    for (int mask = 0; mask < 512; ++mask) {
        vector<IntPoint> points;
        for (int i = 0; i < 9; ++i) {
            if (mask >> i & 1) points.emplace_back(i / 3, i % 3);
        }
        shuffle(points.begin(), points.end(), rng);
        check(points);
    }
    constexpr long long lo = numeric_limits<long long>::min(), hi = numeric_limits<long long>::max();
    for (long long m : {lo, hi - 2147483647}) {
        vector<IntPoint> shifted = {{m, m}, {m + 2147483647, m + 2147483647}, {m + 7, m}, {m, m + 9}};
        auto t = euclidean_mst(shifted);
        sort(t.begin(), t.end());
        vector<pair<int, int>> expected = {{0, 2}, {0, 3}, {1, 3}};
        assert(t == expected);
    }
    vector<IntPoint> far = {{lo, lo}, {hi, hi}, {hi, hi - 1}, {lo + 1, lo}};
    auto t = euclidean_mst(far);
    sort(t.begin(), t.end());
    vector<pair<int, int>> expected = {{0, 3}, {1, 2}, {2, 3}};
    assert(t == expected);
#ifdef __SIZEOF_INT128__
    check_tree({{lo, lo}, {hi, hi}, {lo, hi}, {hi, lo}, {0, 0}});
    check_tree({{lo, lo}, {hi, hi}, {lo, hi}, {lo + 2, hi - 1}, {hi, lo}, {lo, lo}});
    mt19937_64 gen(68341);
    uniform_int_distribution<long long> full(lo, hi);
    for (int k = 0; k < 400; ++k) {
        vector<IntPoint> points(3 + k % 22);
        for (auto &p : points) p = {full(gen), full(gen)};
        check_tree(points);
    }
#endif
    constexpr int B = 1000000000;
    check(vector<IntPoint>(20, {B, -B}));
    check({{-B, -B}, {B, B}, {-B, B}, {B, -B}});
    check({{B, 1}, {-1, B}, {-B, -1}, {1, -B}, {0, -B}});
    check({{-B, -B}, {B, B - 1}, {B - 1, B - 2}, {B - 2, B - 3}, {-B + 1, -B + 1}});
    vector<IntPoint> line;
    for (int i = 0; i < 32768; ++i) line.emplace_back(17 * i, -23 * i);
    shuffle(line.begin(), line.end(), rng);
    auto path = delaunay_triangulation(line);
    assert(path.edges.size() == line.size() - 1 && path.triangles.empty());
    for ([[maybe_unused]] auto [i, j] : path.edges) assert(abs(line[i].x - line[j].x) == 17);
    vector<IntPoint> circle;
    for (int x = -5; x <= 5; ++x) for (int y = -5; y <= 5; ++y) {
        if (x * x + y * y == 25) circle.emplace_back(x * (B / 5), y * (B / 5));
    }
    shuffle(circle.begin(), circle.end(), rng);
    check(circle);
    for (int n : {341, 343, 349, 360, 1023, 1024, 1025}) {
        vector<IntPoint> p(n);
        for (auto &a : p) a = {int(rng() % 30001), int(rng() % 30001)};
        check_tree(p);
        for (auto &a : p) a.x = (a.x - 15000) * 64000;
        check_tree(p);
    }
    vector<IntPoint> repeated;
    for (int x : {-B, -B + 1, -2048, -1, 0, 1, 2048, B - 1, B}) {
        for (int y : {-B, -4194304, 0, 4194304, B}) {
            for (int i = 0; i < 30; ++i) repeated.emplace_back(x, y);
        }
    }
    shuffle(repeated.begin(), repeated.end(), rng);
    check(repeated);
    sort(repeated.begin(), repeated.end());
    check_triangulation(repeated);
    vector<IntPoint> beyond = {{-B - 5, -B - 5}, {B + 5, -B - 5}, {B + 5, B + 5}, {-B - 5, B + 5}};
    while (beyond.size() < 1100) beyond.emplace_back(0, int(beyond.size()) - 550);
    shuffle(beyond.begin(), beyond.end(), rng);
    auto wide = delaunay_triangulation(beyond, false);
    assert(wide.representative.size() == beyond.size() && wide.edges.size() >= beyond.size() - 1);
    uniform_int_distribution<int> large(-B, B);
    for (int trial = 0; trial < 1200; ++trial) {
        vector<IntPoint> p(3 + rng() % 22);
        for (auto &point : p) {
            int x = int(rng() % 9) - 4, y = int(rng() % 9) - 4;
            switch (trial % 6) {
                case 0: point = {large(rng), large(rng)}; break;
                case 1: point = {x, y}; break;
                case 2: point = {x, 5 * x + 2}; break;
                case 3: point = {B - 4 + x, -B + 4 + y}; break;
                case 4: point = {0, large(rng)}; break;
                default: point = circle[rng() % circle.size()];
            }
        }
        if (trial % 5 == 0) p.back() = p.front();
        check(p);
    }
}
