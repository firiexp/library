#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_COMPOSITION_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_COMPOSITION_CPP

#include "taylor_shift.cpp"

namespace fps_composition_detail {
using Row = vector<mint>;

inline int transform_length(int n) {
    int m = 1;
    while (m < n) m *= 2;
    return m;
}

inline mint project(const poly &f, int m, int len, int rows, Row &q, vector<Row> *saved) {
    q.resize(4 * m);
    for (int i = 1; i < len; ++i) q[i] = -f[i];
    mint scale = 1, leading = 1;
    int size = 2 * m;
    for (int w = m; w > 1; w /= 2) {
        q[size] = leading;
        ntt.transform(q, 0);
        bool truncate = m / w >= rows;
        if (saved) {
            saved->push_back(std::move(q));
            scale *= leading * mint::raw(2 * size);
            if (w == 2) break;
            q.reserve(truncate ? size : 2 * size);
            q.resize(size);
        }
        const Row &a = saved ? saved->back() : q;
        for (int i = 0; i < size; ++i) q[i] = a[2 * i] * a[2 * i + 1];
        q.resize(size);
        ntt.transform(q, 1);
        if (w == 2) break;
        leading = q[0];
        if (truncate) size /= 2;
        for (int i = 0; i < size; i += w) {
            q[i] = 0;
            if (truncate) copy_n(q.begin() + size + i + 1, w / 2, q.begin() + i + 1);
            fill(q.begin() + i + w / 2 + 1, q.begin() + i + w, mint(0));
        }
        q.resize(size);
        q.resize(2 * size);
    }
    return scale;
}

inline poly root_power(poly u, int degree) {
    int n = u.size();
    assert(n >= 2 && u[0].val);
    poly a = u.diff() * u.inv(n - 1), y{1};
    u[1] = -mint(degree).inv();
    for (int i = 2; i < n; ++i) u[i] = mint::raw(ntt_mod - ntt_mod / i) * u[ntt_mod % i];
    for (int m = 1; m < n; m *= 2) {
        int r = min(n - m, m);
        poly t = middle_product(y, a.pre(m + r - 1));
        (t *= y.inv(r)).cut(r);
        for (int j = 0; j < r; ++j) t[j] *= u[m + j];
        t *= y.pre(r);
        y.v.insert(y.v.end(), t.begin(), t.begin() + r);
    }
    return y;
}
}

inline poly composition(const poly &f, const poly &g, int n) {
    using namespace fps_composition_detail;
    assert(0 <= n && n <= (1 << 21));
    if (!n || !f.size()) return poly(n);
    mint c = g.size() ? g[0] : mint(0);
    int len = min(n, g.size()), order = 1;
    while (order < len && !g[order].val) ++order;
    if (order >= len || f.size() == 1) {
        poly result(n);
        result[0] = c.val ? f.eval(c) : f[0];
        return result;
    }
    assert(!c.val || f.size() <= (1 << 22));
    int rows = transform_length(min(f.size(), (n - 1) / order + 1));
    while (!g[len - 1].val) --len;
    poly y = c.val ? taylor_shift(f, c).pre(rows) : f.pre(rows);
    if (len == order + 1) {
        poly result(n);
        mint power = 1;
        for (int i = 0; i < rows && i * order < n; ++i) {
            result[i * order] = power * y[i];
            power *= g[order];
        }
        return result;
    }
    if (rows == 2) {
        mint a = y[1];
        y.v.resize(n);
        for (int i = 1; i < len; ++i) y[i] = a * g[i];
        return y;
    }
    int count = min<long long>(n, 1LL * (len - 1) * (f.size() - 1) + 1);
    int m = transform_length(count);
    vector<Row> spectra;
    Row z;
    mint scale = project(g, m, len, rows, z, &spectra);
    z.assign(2 * rows, 0);
    for (int i = 0; i < rows; ++i) z[2 * i] = y[i];
    for (int w = 2; w <= m; w *= 2) {
        auto &q = spectra.back();
        int size = (int)q.size() / 2;
        z.resize(size);
        ntt.transform(z, 0);
        for (int i = 0; i < size; ++i) {
            mint u = q[2 * i], v = q[2 * i + 1];
            q[2 * i] = z[i] * v;
            q[2 * i + 1] = z[i] * u;
        }
        ntt.transform(q, 1);
        if (w == m) {
            scale = scale.inv();
            y.v.resize(n);
            for (int i = 0; i < count; ++i) y[i] = q[size + i] * scale;
            break;
        }
        for (int i = 0; i < size; i += 2 * w) {
            copy_n(q.begin() + size + i, w, z.begin() + i);
            fill_n(z.begin() + i + w, w, mint(0));
        }
        spectra.pop_back();
    }
    return y;
}

inline poly compositional_inverse(const poly &f, int n) {
    assert(0 <= n && n <= (1 << 21) + 1);
    if (!n) return {};
    assert(!f.size() || !f[0].val);
    if (n == 1) return poly(1);
    assert(f.size() >= 2 && f[1].val);
    int len = min(n, f.size());
    while (len > 2 && !f[len - 1].val) --len;
    mint scale = f[1].inv();
    if (len == 2) {
        poly g(n);
        g[1] = scale;
        return g;
    }
    using namespace fps_composition_detail;
    int m = transform_length(n - 1);
    Row q;
    project(f, m, len, m, q, nullptr);
    poly h(n - 1);
    for (int i = 0; i < n - 1; ++i) h[i] = q[2 * i + 1];
    Row().swap(q);
    h = root_power(std::move(h), m);
    h.v.resize(n);
    for (int i = n - 1; i > 0; --i) h[i] = h[i - 1] * scale;
    h[0] = 0;
    return h;
}

#endif

/**
 * @brief 形式的冪級数の合成と合成逆元
 */
