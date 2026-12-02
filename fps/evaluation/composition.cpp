#ifndef FIRIEXP_LIBRARY_FPS_COMPOSITION_CPP
#define FIRIEXP_LIBRARY_FPS_COMPOSITION_CPP

#include "taylor_shift.cpp"

namespace fps_composition_detail {

vector<mint> pack_rows(const vector<mint> &rows, int width, int length) {
    vector<mint> packed(length);
    for (int i = 0; i < (int)rows.size(); i += width) {
        copy_n(rows.begin() + i, width, packed.begin() + 2 * i);
    }
    return packed;
}

void unpack_rows(const vector<mint> &packed, int offset, int width, vector<mint> &rows) {
    for (int i = 0; i < (int)rows.size(); i += width) {
        copy_n(packed.begin() + offset + 2 * i, width, rows.begin() + i);
    }
}

}

poly composition(const poly &f, const poly &g, int n) {
    using namespace fps_composition_detail;
    if (n == 0 || f.size() == 0) return poly(n);
    mint constant = g.size() ? g[0] : mint(0);
    if (n == 1 || g.size() <= 1 || f.size() == 1) {
        poly result(n);
        result[0] = constant == mint(0) ? f[0] : f.eval(constant);
        return result;
    }

    int size = 1;
    while (size < n) size *= 2;
    assert(constant == mint(0) || f.size() <= (1 << 22));
    poly values = constant == mint(0) ? f.pre(size) : taylor_shift(f, constant).pre(size);
    vector<mint> denominator(size);
    for (int i = 1; i < min(n, g.size()); ++i) denominator[i] = -g[i];

    vector<vector<mint>> spectra;
    for (int width = size; width > 1; width /= 2) {
        spectra.push_back(pack_rows(denominator, width, 4 * size));
        auto &q = spectra.back();
        q[2 * size] = 1;
        ntt.transform(q, 0);
        if (width == 2) break;
        vector<mint> even_product(2 * size);
        for (int i = 0; i < 2 * size; ++i) even_product[i] = q[2 * i] * q[2 * i + 1];
        ntt_ifft(even_product);
        even_product[0] -= 1;
        unpack_rows(even_product, 0, width / 2, denominator);
    }

    for (int width = 2; width <= size; width *= 2) {
        auto lifted = pack_rows(values.v, width / 2, 2 * size);
        ntt.transform(lifted, 0);
        auto &q = spectra.back();
        for (int i = 0; i < 2 * size; ++i) {
            mint at_x = q[2 * i], at_minus_x = q[2 * i + 1];
            q[2 * i] = lifted[i] * at_minus_x;
            q[2 * i + 1] = lifted[i] * at_x;
        }
        ntt_ifft(q);
        unpack_rows(q, 2 * size, width, values.v);
        spectra.pop_back();
    }
    values.v.resize(n);
    return values;
}

poly compositional_inverse(const poly &f, int n) {
    if (n == 0) return poly();
    assert(f.size() == 0 || f[0] == mint(0));
    if (n == 1) return poly(1);
    assert(f.size() >= 2 && f[1] != mint(0));
    poly g(vector<mint>{0, f[1].inv()});
    while (g.size() < n) {
        int known = g.size();
        int next = min(n, 2 * known - 1);
        poly composed = composition(f, g, next);
        poly error(vector<mint>(composed.v.begin() + known, composed.v.end()));
        poly correction = error * g.diff().pre(next - known);
        g.v.resize(next);
        for (int i = known; i < next; ++i) g[i] = -correction[i - known];
    }
    return g;
}

#endif

/**
 * @brief 形式的冪級数の合成と合成逆元
 */
