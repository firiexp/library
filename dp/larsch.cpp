#ifndef FIRIEXP_LIBRARY_DP_LARSCH_CPP
#define FIRIEXP_LIBRARY_DP_LARSCH_CPP

template<class F>
class Larsch {
    struct Column {
        int parent, original;
    };

    struct Level {
        int size, step, row = 0, bound = 0;
        vector<Column> columns;
    };

    F value;
    vector<Level> levels;

    int original_column(int level, int col) const {
        return level == 0 ? col : levels[level].columns[col].original;
    }

    bool improves(int level, int row, int best, int candidate) {
        int original_row = (row + 1) * levels[level].step - 1;
        return value(original_row, original_column(level, candidate)) <
               value(original_row, original_column(level, best));
    }

    void add_column(int level, int col) {
        auto &state = levels[level];
        Column next{col, original_column(level - 1, col)};
        auto &columns = state.columns;
        while ((int)columns.size() > state.row) {
            int row = (int)columns.size() - 1;
            int original_row = (row + 1) * state.step - 1;
            if (!(value(original_row, next.original) < value(original_row, columns.back().original))) break;
            columns.pop_back();
        }
        if ((int)columns.size() < state.size) columns.push_back(next);
    }

    int reduce(int level) {
        auto &child = levels[level];
        int row = child.row;
        if (row > 0) add_column(level, 2 * row - 1);
        add_column(level, 2 * row);
        return child.columns[advance(level)].parent;
    }

    int advance(int level) {
        auto &state = levels[level];
        int row = state.row++;
        if (row % 2) return improves(level, row, state.bound, row) ? row : state.bound;
        int best = state.bound;
        state.bound = row + 1 == state.size ? row : reduce(level + 1);
        for (int col = best + 1; col <= state.bound; ++col) {
            if (improves(level, row, best, col)) best = col;
        }
        return best;
    }

public:
    Larsch(int n, F value) : value(move(value)) {
        assert(n >= 0);
        levels.push_back({n, 1, 0, 0, {}});
        while (n > 1) {
            int step = 2 * levels.back().step;
            n /= 2;
            levels.push_back({n, step, 0, 0, {}});
            levels.back().columns.reserve(n);
        }
    }

    int next() {
        if (levels[0].row == levels[0].size) return -1;
        return advance(0);
    }
};

#endif

/**
 * @brief オンライン Monge DP(LARSCH)
 */
