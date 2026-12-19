#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_UNDOABLE_LI_CHAO_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_UNDOABLE_LI_CHAO_TREE_CPP

template<class T, bool get_max = false>
class UndoableLiChaoTree {
    struct Line {
        T a = 0, b = 0;
        int id = -1;

        T get(T x) const { return a * x + b; }
        bool better(const Line &other, T x) const {
            T a = get(x), b = other.get(x);
            return a == b ? id < other.id : (get_max ? a > b : a < b);
        }
    };

    int next_id = 0;
    vector<T> xs;
    vector<Line> seg;
    vector<pair<int, Line>> history;

public:
    using Snapshot = pair<size_t, int>;

    explicit UndoableLiChaoTree(vector<T> coordinates) : xs(move(coordinates)) {
        sort(xs.begin(), xs.end());
        xs.erase(unique(xs.begin(), xs.end()), xs.end());
        seg.resize(max(size_t(1), 4 * xs.size()));
    }

    Snapshot snapshot() const { return {history.size(), next_id}; }

    void rollback(Snapshot state) {
        assert(state.first <= history.size() && state.second <= next_id);
        next_id = state.second;
        while (history.size() > state.first) {
            auto [k, line] = history.back();
            seg[k] = line;
            history.pop_back();
        }
    }

    int add_line(T a, T b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        Line line{a, b, id};
        int k = 1, l = 0, r = (int)xs.size();
        while (l < r) {
            if (seg[k].id == -1) {
                history.emplace_back(k, seg[k]);
                seg[k] = line;
                return id;
            }
            int m = l + (r - l) / 2;
            bool left = line.better(seg[k], xs[l]);
            bool mid = line.better(seg[k], xs[m]);
            if (mid) {
                history.emplace_back(k, seg[k]);
                swap(seg[k], line);
            }
            if (r - l == 1) return id;
            if (left != mid) {
                k *= 2;
                r = m;
            } else if (line.better(seg[k], xs[r - 1])) {
                k = k * 2 + 1;
                l = m;
            } else return id;
        }
        return id;
    }

    pair<T, int> query_with_id(T x) const {
        int n = (int)xs.size();
        int i = lower_bound(xs.begin(), xs.end(), x) - xs.begin();
        if (i == n || xs[i] != x) return {get_max ? -INF<T> : INF<T>, -1};
        Line best;
        int k = 1, l = 0, r = n;
        while (l < r) {
            if (seg[k].id == -1) break;
            if (best.id == -1 || seg[k].better(best, x)) best = seg[k];
            if (r - l == 1) break;
            int m = l + (r - l) / 2;
            if (i < m) {
                k *= 2;
                r = m;
            } else {
                k = k * 2 + 1;
                l = m;
            }
        }
        if (best.id == -1) return {get_max ? -INF<T> : INF<T>, -1};
        return make_pair(best.get(x), best.id);
    }

    T query(T x) const {
        return query_with_id(x).first;
    }
};

#endif

/**
 * @brief 直線の追加を取り消せる Li Chao Tree
 */
