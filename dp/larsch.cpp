#ifndef FIRIEXP_LIBRARY_DP_LARSCH_CPP
#define FIRIEXP_LIBRARY_DP_LARSCH_CPP

template<class F>
class Larsch {
    struct Level {
        int size, step, bound = 0;
        vector<int> columns;
    };

    F value;
    vector<Level> levels;
    int current = 0;

    void add(Level &child, int row, int next) {
        auto &cols = child.columns;
        assert(row <= (int)cols.size());
        while ((int)cols.size() > row) {
            int r = (int)cols.size() * child.step - 1;
            if (!(value(r, next) < value(r, cols.back()))) break;
            cols.pop_back();
        }
        if ((int)cols.size() < child.size) cols.push_back(next);
    }

    template<bool top>
    int advance(Level *level, int row, int r) {
        auto original = [&](int col) { return top ? col : level->columns[col]; };
        int pos = level->bound, best = original(pos);
        if (row & 1) {
            int col = original(row);
            if (value(r, col) < value(r, best)) {
                level->bound = row;
                return col;
            }
            return best;
        }
        int last;
        if (row + 1 < level->size) {
            auto &child = level[1];
            if (row) add(child, row / 2, original(row - 1));
            add(child, row / 2, original(row));
            last = advance<false>(&child, row / 2, r + level->step);
        } else {
            last = original(row);
        }
        int col = best;
        while (col != last) {
            assert(col < last && pos < row);
            col = original(++pos);
            if (value(r, col) < value(r, best)) best = col;
        }
        level->bound = pos;
        return best;
    }

public:
    Larsch(int n, F value) : value(std::move(value)) {
        assert(n >= 0);
        int depth = 1;
        for (int m = n; m > 1; m /= 2) ++depth;
        levels.resize(depth);
        levels[0].size = n;
        levels[0].step = 1;
        for (int i = 1; i < depth; ++i) {
            n /= 2;
            levels[i].size = n;
            levels[i].step = 2 * levels[i - 1].step;
            levels[i].columns.reserve(n);
        }
    }

    int next() {
        if (current == levels[0].size) return -1;
        int row = current++;
        return advance<true>(levels.data(), row, row);
    }
};

#endif

/**
 * @brief オンライン Monge DP(LARSCH)
 */
