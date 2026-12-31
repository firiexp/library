#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_SUM_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_SUM_CPP

#include "centroid_decomposition.cpp"

namespace range_contour_detail {
struct Index {
    using U = unsigned long long;
    using Adjacency = centroid_decomposition_detail::Graph;

    struct Branch {
        unsigned offset = 0;
        int size = 0, other_size = -1;
    };
    struct Path {
        size_t center;
        int size, extra, parent;
        Branch branch;
    };

    int span = 0;
    vector<unsigned> id;
    vector<Path> paths;
    vector<size_t> offset;
    vector<int> distance;
    vector<U> bit;

    void allocate(Path &path, vector<Branch> &rows, int first, size_t &end) {
        int last = rows.size();
        if (last - first <= 2) {
            if (first < last) path.size = rows[first].size;
            if (last - first == 2) {
                auto &a = rows[first], &b = rows[first + 1];
                path.extra = b.size;
                b.offset = a.size;
                b.other_size = -a.size;
                a.size = -a.size;
                a.other_size = -b.size;
            }
            span = max(span, path.size - 1 + max(1, path.extra));
            end += path.size + size_t(path.extra);
        } else {
            int second = 1;
            for (int j = first; j < last; ++j) {
                int size = rows[j].size;
                second = max(second, min(path.size, size));
                path.size = max(path.size, size);
            }
            span = max(span, path.size - 1 + second);
            end += path.size;
            for (int j = first; j < last; ++j) {
                auto &b = rows[j];
                b.offset = end - path.center;
                end += b.size;
                b.other_size = path.size;
            }
        }
    }

    template<class Graph>
    Index(const Graph &g, int root) : id(g.size()), paths(g.size()), offset(g.size()) {
        bit.resize(prepare(g, root));
    }

    template<class Graph>
    size_t prepare(const Graph &g, int root) {
        assert(g.empty() || (0 <= root && size_t(root) < g.size()));
        int height = 0;
        for (int k = g.size(); k; k /= 2) ++height;
        vector<Branch> rows;
        rows.reserve(g.size());
        distance.reserve(g.size() * height);
        struct History {
            int distance;
            unsigned prev;
        };
        unique_ptr<History[]> history(new History[2 * g.size()]);
        vector<unsigned> base(height + 1), next_row(height);
        int position = 0;
        size_t end = 0;
        auto visit = [&](const auto &order, int l, int r, int i, int parent, int depth) {
            int v = order[i].vertex;
            int first = rows.size();
            unsigned start = base[depth] - l;
            base[depth + 1] = start + r;
            auto at = [&](int j) -> int& { return history[start + j].distance; };
            auto record = [&](int j, int d) {
                int u = order[j].vertex;
                history[start + j] = {d, id[u]};
                id[u] = start + j;
                rows.back().size = max(rows.back().size, d + 1);
            };
            at(i) = 0;
            for (int j = i + 1; j < i + order[i].size; ++j) {
                if (order[j].up == i) rows.push_back({});
                record(j, at(order[j].up) + 1);
            }
            if (l < i) {
                rows.push_back({});
                int d = 0;
                for (int j = i; j > l; j = order[j].up) {
                    at(order[j].up) = j;
                    ++d;
                }
                int next = l;
                for (int j = l; j < i; ++j) {
                    if (j == next) {
                        next = at(j);
                        record(j, d--);
                    } else record(j, at(order[j].up) + 1);
                }
                for (int j = i + order[i].size; j < r; ++j)
                    record(j, at(order[j].up) + 1);
            }
            unsigned t = id[v];
            auto &path = paths[position];
            id[v] = position++;
            offset[v] = distance.size();
            path = {end, 1, 0, parent < 0 ? -1 : int(id[parent]), {}};
            if (depth) path.branch = rows[next_row[depth - 1]++];
            next_row[depth] = first;
            allocate(path, rows, first, end);
            for (int j = 0; j < depth; ++j) {
                auto [e, prev] = history[t];
                distance.push_back(e);
                t = prev;
            }
        };
        centroid_decomposition_detail::Decomposition{}.build(g, root, visit);
        assert(position == (int)g.size());
        return end;
    }

    const Path &path(int v) const {
        assert(0 <= v && size_t(v) < paths.size());
        return paths[id[v]];
    }

    template<class F>
    void ancestors(int v, const Path &path, F f) const {
        size_t i = offset[v];
        for (auto p = &path; p->parent >= 0; ) {
            const auto &b = p->branch;
            p = &paths[p->parent];
            f(b, p->center, distance[i++]);
        }
    }

    template<class F>
    void point(int v, F f) const {
        const auto &p = path(v);
        f(p.center, p.size, 0);
        if (p.extra) f(p.center + p.size, p.extra, 0);
        ancestors(v, p, [&](const Branch &b, size_t center, int d) {
            f(center + b.offset, abs(b.size), d);
            if (b.other_size > 0) f(center, b.other_size, d);
        });
    }

    template<class F>
    void range(int v, int l, int r, F f) const {
        if (l >= r || r <= 0 || l >= span) return;
        const auto &p = path(v);
        auto row = [&](size_t offset, int size, int first, int last, bool neg) {
            if (first < size) f(offset, size, first, min(size, last), neg);
        };
        row(p.center, p.size, max(l, 0), r, false);
        if (r > 1) row(p.center + p.size, p.extra, max(1, l), r, false);
        ancestors(v, p, [&](const Branch &b, size_t center, int d) {
            if (d >= r) return;
            int first = max(l, d) - d, last = r - d;
            row(center + max(-b.size, 0), abs(b.other_size), first, last, false);
            if (b.other_size > 0) row(center + b.offset, b.size, first, last, true);
        });
    }
};
}

class RangeContourSum : private range_contour_detail::Index {
    U total = 0;

    void init(const vector<long long> &values) {
        assert(paths.size() == values.size());
        for (int v = 0; v < (int)values.size(); ++v) {
            total += values[v];
            point(v, [&](size_t offset, int, int d) { bit[offset + d] += values[v]; });
        }
        auto build = [&](size_t offset, int size) {
            for (int i = 0; i < size; ++i) {
                int parent = i | (i + 1);
                if (parent < size) bit[offset + parent] += bit[offset + i];
            }
        };
        for (const auto &p : paths) {
            if (!p.extra) build(p.center, p.size);
            if (p.branch.other_size != -1)
                build(paths[p.parent].center + p.branch.offset, abs(p.branch.size));
        }
    }

public:
    RangeContourSum(const vector<vector<int>> &g, const vector<long long> &values) : Index(g, 0) {
        init(values);
    }

    RangeContourSum(const vector<pair<int, int>> &edges, const vector<long long> &values)
        : Index(Adjacency(values.size(), edges), 0) {
        init(values);
    }

    void add(int v, long long x) {
        total += x;
        point(v, [&](size_t offset, int size, int d) {
            do {
                bit[offset + d] += x;
                d |= d + 1;
            } while (d < size);
        });
    }

    long long query(int v, int l, int r) const {
        assert(0 <= v && size_t(v) < paths.size());
        if (l <= 0 && r >= span) return total;
        if (r == 1 && l < 1) return bit[path(v).center];
        U answer = 0;
        range(v, l, r, [&](size_t offset, int, int first, int last, bool neg) {
            U sum = 0;
            for (; last > 0; last &= last - 1) sum += bit[offset + last - 1];
            for (; first > 0; first &= first - 1) sum -= bit[offset + first - 1];
            answer += neg ? -sum : sum;
        });
        return answer;
    }
};

#endif

/**
 * @brief 木の頂点加算・距離区間和
 */
