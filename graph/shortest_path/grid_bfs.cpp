#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_GRID_BFS_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_GRID_BFS_CPP

#include "generated_shortest_path.cpp"

struct GridPaths {
    int h, w;
    ShortestPaths<int> paths;

    int dist(int r, int c) const {
        assert(0 <= r && r < h && 0 <= c && c < w);
        return paths.dist[r * w + c];
    }

    vector<pair<int, int>> path_to(int r, int c) const {
        if (r < 0 || r >= h || c < 0 || c >= w) return {};
        int v = r * w + c;
        if (paths.dist[v] == INF<int>) return {};
        vector<pair<int, int>> path(size_t(paths.dist[v]) + 1);
        for (int i = paths.dist[v]; i >= 0; --i) {
            path[i] = {v / w, v % w};
            v = paths.parent[v];
        }
        return path;
    }
};

struct GridPath {
    int dist;
    vector<pair<int, int>> path;
};

namespace grid_bfs_detail {
    template<bool To, class Sources, class Passable>
    auto search(int h, int w, const Sources &src, int tr, int tc, Passable &passable) {
        assert(h >= 0 && w >= 0 && 1LL * h * w <= numeric_limits<int>::max());
#ifndef NDEBUG
        for (auto [r, c] : src) assert(0 <= r && r < h && 0 <= c && c < w);
#endif
        enum : unsigned char { unseen, source, down, up, right, left, wall };
        int n = h * w;
        ShortestPaths<int> paths;
        vector<unsigned char> direction;
        if constexpr (To) {
            assert(0 <= tr && tr < h && 0 <= tc && tc < w);
            if (src.empty() || !passable(tr, tc)) return GridPath{INF<int>, {}};
            if (find(src.begin(), src.end(), pair<int, int>{tr, tc}) != src.end()) {
                return GridPath{0, {{tr, tc}}};
            }
            if (src.size() == 1 && !passable(src.front().first, src.front().second)) return GridPath{INF<int>, {}};
            direction.resize(n);
        } else {
            paths.dist.assign(n, INF<int>);
            paths.parent.assign(n, -1);
            if (src.empty()) return GridPaths{h, w, std::move(paths)};
        }
        unique_ptr<int[]> q(new int[n]);
        int count = 0;
        auto add = [&](int v, int r, int c, int p, unsigned char dir) {
            if constexpr (To) {
                if (direction[v]) return;
                if (!passable(r, c)) {
                    direction[v] = wall;
                    return;
                }
                direction[v] = dir;
            } else {
                if (paths.dist[v] != INF<int> || !passable(r, c)) return;
                assert(p < 0 || paths.dist[p] + 1 < INF<int>);
                paths.dist[v] = p < 0 ? 0 : paths.dist[p] + 1;
                paths.parent[v] = p;
            }
            assert(count < n);
            q[count++] = v;
        };
        for (auto [r, c] : src) add(r * w + c, r, c, -1, source);
        int d = 0, end = count;
        for (int i = 0; i < count; ++i) {
            int v = q[i];
            if constexpr (To) {
                if (i == end) {
                    end = count;
                    ++d;
                }
                if (v == tr * w + tc) break;
            }
            int r = v / w, c = v % w;
            if (r > 0) add(v - w, r - 1, c, v, down);
            if (r + 1 < h) add(v + w, r + 1, c, v, up);
            if (c > 0) add(v - 1, r, c - 1, v, right);
            if (c + 1 < w) add(v + 1, r, c + 1, v, left);
        }
        if constexpr (To) {
            int v = tr * w + tc;
            if (direction[v] == unseen) return GridPath{INF<int>, {}};
            const int back[] = {0, 0, w, -w, 1, -1};
            assert(d < INF<int>);
            vector<pair<int, int>> path(size_t(d) + 1);
            for (int i = d; i >= 0; --i) {
                path[i] = {v / w, v % w};
                v += back[direction[v]];
            }
            return GridPath{d, std::move(path)};
        } else return GridPaths{h, w, std::move(paths)};
    }
}

template<class Passable>
GridPaths grid_bfs(int h, int w, const vector<pair<int, int>> &src, Passable passable) {
    return grid_bfs_detail::search<false>(h, w, src, -1, -1, passable);
}

template<class Passable>
GridPaths grid_bfs(int h, int w, int sr, int sc, Passable passable) {
    return grid_bfs_detail::search<false>(h, w, array{pair{sr, sc}}, -1, -1, passable);
}

template<class Passable>
GridPath grid_bfs_to(int h, int w, const vector<pair<int, int>> &src, int tr, int tc, Passable passable) {
    return grid_bfs_detail::search<true>(h, w, src, tr, tc, passable);
}

template<class Passable>
GridPath grid_bfs_to(int h, int w, int sr, int sc, int tr, int tc, Passable passable) {
    return grid_bfs_detail::search<true>(h, w, array{pair{sr, sc}}, tr, tc, passable);
}

#endif

/**
 * @brief グリッドの4近傍最短路
 */
