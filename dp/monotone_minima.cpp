#ifndef FIRIEXP_LIBRARY_DP_MONOTONE_MINIMA_CPP
#define FIRIEXP_LIBRARY_DP_MONOTONE_MINIMA_CPP

template<class F>
vector<int> monotone_minima(int height, int width, F select) {
    assert(height >= 0 && width >= 0);
    if (width <= 1) return vector<int>(height, width - 1);
    vector<int> argmin(height);
    auto minimum = [&](int row, int left, int right) {
        for (int col = left + 1; col <= right; ++col) {
            if (select(row, left, col)) left = col;
        }
        return left;
    };
    auto solve = [&](auto&& self, int top, int bottom, int left, int right) -> void {
        while (top < bottom) {
            if (left == right) {
                fill(argmin.begin() + top, argmin.begin() + bottom, left);
                return;
            }
            int row = top + (bottom - top) / 2;
            int best = minimum(row, left, right);
            argmin[row] = best;
            if (bottom - top >= 8) {
                if (bottom == height && best == left) {
                    fill(argmin.begin() + top, argmin.begin() + row, left);
                    top = row + 1;
                    --bottom;
                    right = minimum(bottom, left, right);
                    argmin[bottom] = right;
                    continue;
                }
                if (top == 0 && best == right) {
                    fill(argmin.begin() + row + 1, argmin.begin() + bottom, right);
                    bottom = row;
                    left = minimum(top, left, right);
                    argmin[top] = left;
                    ++top;
                    continue;
                }
            }
            if (top < row) self(self, top, row, left, best);
            top = row + 1;
            left = best;
        }
    };
    solve(solve, 0, height, 0, width - 1);
    return argmin;
}

#endif

/**
 * @brief Monotone Minima
 */
