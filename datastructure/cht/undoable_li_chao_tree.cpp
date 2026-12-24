#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_UNDOABLE_LI_CHAO_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_UNDOABLE_LI_CHAO_TREE_CPP

template<class T, bool get_max = false>
class UndoableLiChaoTree {
    struct Line {
        T a = 0, b = 0;
        int id = -1;

        pair<T, int> get(T x) const { return {a * x + b, id}; }
    };

    struct Change { T a, b; int id, k; };

    static bool better(pair<T, int> a, pair<T, int> b) {
        if (a.first == b.first) return a.second < b.second;
        return get_max ? a.first > b.first : a.first < b.first;
    }

    int next_id = 0;
    vector<T> xs;
    vector<Line> seg;
    vector<Change> history;

public:
    using Snapshot = pair<size_t, int>;

    explicit UndoableLiChaoTree(vector<T> coordinates) : xs(std::move(coordinates)) {
        sort(xs.begin(), xs.end());
        xs.erase(unique(xs.begin(), xs.end()), xs.end());
        seg.resize(xs.size());
    }

    Snapshot snapshot() const { return {history.size(), next_id}; }

    void rollback(Snapshot state) {
        assert(state.first <= history.size() && state.second <= next_id);
        assert(state.second >= 0);
        next_id = state.second;
        while (history.size() > state.first) {
            auto [a, b, id, k] = history.back();
            seg[k] = {a, b, id};
            history.pop_back();
        }
    }

    int add_line(T a, T b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        Line line{a, b, id};
        int l = 0, r = (int)xs.size();
        while (l < r) {
            int m = l + (r - l) / 2;
            Line &cur = seg[m];
            if (cur.id == -1 || better(line.get(xs[m]), cur.get(xs[m]))) {
                history.push_back({cur.a, cur.b, cur.id, m});
                swap(cur, line);
                if (line.id == -1) break;
            }
            bool left = get_max ? line.a < cur.a : line.a > cur.a;
            T x = left ? xs[l] : xs[r - 1];
            if (!better(line.get(x), cur.get(x))) break;
            if (left) r = m;
            else l = m + 1;
        }
        return id;
    }

    pair<T, int> query_with_id(T x) const {
        pair<T, int> empty{get_max ? -INF<T> : INF<T>, -1};
        if (xs.empty() || x < xs.front() || xs.back() < x) return empty;
        auto best = empty;
        int l = 0, r = (int)xs.size();
        while (l < r) {
            int m = l + (r - l) / 2;
            if (seg[m].id == -1) {
                if (best.second == -1 || !binary_search(xs.begin() + l, xs.begin() + r, x)) return empty;
                return best;
            }
            auto value = seg[m].get(x);
            if (best.second == -1 || better(value, best)) best = value;
            if (xs[m] == x) return best;
            if (x < xs[m]) r = m;
            else l = m + 1;
        }
        return empty;
    }

    T query(T x) const {
        return query_with_id(x).first;
    }
};

#endif

/**
 * @brief 直線の追加を取り消せる Li Chao Tree
 */
