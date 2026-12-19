#ifndef FIRIEXP_LIBRARY_DP_MONOTONE_MINIMA_CPP
#define FIRIEXP_LIBRARY_DP_MONOTONE_MINIMA_CPP

template<class F>
vector<int> monotone_minima(int height, int width, F select) {
    assert(height >= 0 && width >= 0);
    vector<int> argmin(height, -1);
    if (width == 0) return argmin;
    auto solve = [&](auto &&self, int top, int bottom, int left, int right) -> void {
        if (top == bottom) return;
        int row = top + (bottom - top) / 2;
        int best = left;
        for (int col = left + 1; col <= right; ++col) {
            if (select(row, best, col)) best = col;
        }
        argmin[row] = best;
        self(self, top, row, left, best);
        self(self, row + 1, bottom, best, right);
    };
    solve(solve, 0, height, 0, width - 1);
    return argmin;
}

#endif

/**
 * @brief Monotone Minima
 */
