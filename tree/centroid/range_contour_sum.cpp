#ifndef FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_SUM_CPP
#define FIRIEXP_LIBRARY_TREE_CENTROID_RANGE_CONTOUR_SUM_CPP

#include "../../graph/internal/csr.cpp"
#include "centroid_decomposition.cpp"

namespace range_contour_detail {
struct Index {
    using U = unsigned long long;

    struct Adjacency : graph_detail::CSR<graph_detail::CSRKind::undirected> {
        using CSR::CSR;
        struct Row {
            vector<int>::const_iterator first, last;
            auto begin() const { return first; }
            auto end() const { return last; }
        };
        Row operator[](int v) const {
            return {elist.begin() + start[v], elist.begin() + start[v + 1]};
        }
        size_t size() const { return start.size() - 1; }
        bool empty() const { return size() == 0; }
    };

    struct Branch {
        size_t offset, other;
        int size, other_size;
    };
    struct Step {
        int row, distance;
    };
    struct Path {
        size_t offset, center;
        int depth, size, extra, row;
    };

    vector<Path> paths;
    vector<Step> steps;
    vector<Branch> rows;
    vector<U> bit;

    void allocate(Path &path, int first, size_t &end) {
        int last = rows.size();
        if (last - first == 2) {
            auto &a = rows[first], &b = rows[first + 1];
            a.offset = b.other = end;
            end += a.size;
            b.offset = a.other = end;
            end += b.size;
            a.other_size = -b.size;
            b.other_size = -a.size;
            path.size = a.size;
            path.extra = b.size;
        } else {
            for (int j = first; j < last; ++j) path.size = max(path.size, rows[j].size);
            end += path.size;
            for (int j = first; j < last; ++j) {
                auto &b = rows[j];
                b.offset = end;
                end += b.size;
                b.other = path.center;
                b.other_size = path.size;
            }
        }
    }

    template<class Graph>
    Index(const Graph &g, int root) : paths(g.size()) {
        int height = 0;
        for (int k = g.size(); k; k /= 2) ++height;
        rows.reserve(g.size());
        steps.reserve(g.size() * height);
        struct History {
            Step step;
            unsigned prev;
        };
        unique_ptr<History[]> history(new History[2 * g.size()]);
        vector<unsigned> head(g.size()), base(height + 1);
        size_t end = 0;
        auto visit = [&](const auto &order, int l, int r, int i, int, int depth) {
            int v = order[i].vertex;
            int first = rows.size();
            unsigned start = base[depth] - l;
            base[depth + 1] = start + r;
            auto at = [&](int j) -> Step& { return history[start + j].step; };
            auto record = [&](int j, int d) {
                int u = order[j].vertex;
                history[start + j] = {{int(rows.size()) - 1, d}, head[u]};
                head[u] = start + j;
                rows.back().size = max(rows.back().size, d + 1);
            };
            at(i).distance = 0;
            for (int j = i + 1; j < i + order[i].size; ++j) {
                if (order[j].up == i) rows.push_back({});
                record(j, at(order[j].up).distance + 1);
            }
            if (l < i) {
                rows.push_back({});
                int d = 0;
                for (int j = i; j > l; j = order[j].up) {
                    at(order[j].up).row = j;
                    ++d;
                }
                int next = l;
                for (int j = l; j < i; ++j) {
                    if (j == next) {
                        next = at(j).row;
                        record(j, d--);
                    } else record(j, at(order[j].up).distance + 1);
                }
                for (int j = i + order[i].size; j < r; ++j)
                    record(j, at(order[j].up).distance + 1);
            }
            unsigned t = head[v];
            auto &path = paths[v];
            path = {steps.size(), end, depth, 1, 0, depth ? history[t].step.row : -1};
            allocate(path, first, end);
            for (int j = 0; j < depth; ++j) {
                auto [e, prev] = history[t];
                steps.push_back({j + 1 < depth ? history[prev].step.row : -1, e.distance});
                t = prev;
            }
            return [](int) {};
        };
        centroid_decomposition_detail::Decomposition{}.build(g, root, visit);
        bit.resize(end);
    }

    template<class F>
    void ancestors(const Path &path, F f) const {
        int row = path.row;
        for (int i = 0; i < path.depth; ++i) {
            auto [next, d] = steps[path.offset + i];
            f(rows[row], d);
            row = next;
        }
    }

    template<class F>
    void point(int v, F f) const {
        const auto &p = paths[v];
        f(p.center, p.size, 0);
        if (p.extra) f(p.center + p.size, p.extra, 0);
        ancestors(p, [&](const Branch &b, int d) {
            f(b.offset, b.size, d);
            if (b.other_size > 0) f(b.other, b.other_size, d);
        });
    }

    template<class F>
    void range(int v, int l, int r, F f) const {
        if (l >= r || r <= 0 || l >= (int)paths.size()) return;
        const auto &p = paths[v];
        auto row = [&](size_t offset, int size, int first, int last, bool neg) {
            if (first < size) f(offset, size, first, min(size, last), neg);
        };
        row(p.center, p.size, max(l, 0), r, false);
        if (r > 1) row(p.center + p.size, p.extra, max(1, l), r, false);
        ancestors(p, [&](const Branch &b, int d) {
            if (d >= r) return;
            int first = max(l, d) - d, last = r - d;
            row(b.other, abs(b.other_size), first, last, false);
            if (b.other_size > 0) row(b.offset, b.size, first, last, true);
        });
    }
};
}

class RangeContourSum : private range_contour_detail::Index {
    void init(const vector<long long> &values) {
        assert(paths.size() == values.size());
        for (int v = 0; v < (int)values.size(); ++v)
            point(v, [&](size_t offset, int, int d) { bit[offset + d] += values[v]; });
        auto build = [&](size_t offset, int size) {
            for (int i = 0; i < size; ++i) {
                int parent = i | (i + 1);
                if (parent < size) bit[offset + parent] += bit[offset + i];
            }
        };
        for (auto b : rows) build(b.offset, b.size);
        for (auto p : paths) if (!p.extra) build(p.center, p.size);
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
        point(v, [&](size_t offset, int size, int d) {
            for (int i = d; i < size; i |= i + 1) bit[offset + i] += x;
        });
    }

    long long query(int v, int l, int r) const {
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
