#ifndef FIRIEXP_LIBRARY_FPS_CORE_POLY_GCD_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_POLY_GCD_CPP

#include "../internal/poly.cpp"

namespace poly_gcd_detail {
    struct Matrix {
        poly a{vector<mint>{1}}, b, c, d{vector<mint>{1}};

        static constexpr int threshold = 32;

        static poly dot(const poly& a, const poly& b, const poly& x, const poly& y) {
            poly result = a * x;
            result += b * y;
            result.shrink();
            return result;
        }

        int width() const {
            return max({a.size(), b.size(), c.size(), d.size()});
        }

        static void transform(poly& f, int n) {
            f.v.resize(n);
            ntt.transform(f.v, 0);
        }

        Matrix spectrum(int size) const {
            int n = 1;
            while (n < size) n <<= 1;
            Matrix m = *this;
            for (poly* f : {&m.a, &m.b, &m.c, &m.d}) transform(*f, n);
            return m;
        }

        void multiply_column(poly& f, poly& g) const {
            int n = a.size();
            transform(f, n);
            transform(g, n);
            for (int i = 0; i < n; ++i) {
                mint x = f[i], y = g[i];
                f[i] = a[i] * x + b[i] * y;
                g[i] = c[i] * x + d[i] * y;
            }
            ntt_ifft(f.v);
            ntt_ifft(g.v);
            f.shrink();
            g.shrink();
        }

        void apply(poly& f, poly& g) const {
            if (width() > threshold) {
                spectrum(f.size()).multiply_column(f, g);
                return;
            }
            poly next = dot(a, b, f, g);
            g = dot(c, d, f, g);
            f = std::move(next);
        }

        Matrix operator*(Matrix r) const {
            int n = width(), m = r.width();
            if (min(n, m) <= threshold) {
                return {dot(a, b, r.a, r.c), dot(a, b, r.b, r.d),
                        dot(c, d, r.a, r.c), dot(c, d, r.b, r.d)};
            }
            Matrix t = spectrum(n + m - 1);
            t.multiply_column(r.a, r.c);
            t.multiply_column(r.b, r.d);
            return r;
        }

        void divide(poly& f, poly& g) {
            int m = g.size() - 1, len = f.size() - m;
            swap(a, c);
            swap(b, d);
            if (len > 16) {
                auto [q, remainder] = f.divmod(g);
                f = std::move(g);
                g = std::move(remainder);
                c -= q * a;
                d -= q * b;
                return;
            }
            if (len > 0) {
                mint inv = g[m].inv();
                auto subtract = [&](poly& x, const poly& y, int i, mint q) {
                    if (y.size() == 0) return;
                    if (x.size() < i + y.size()) x.v.resize(i + y.size());
                    for (int j = 0; j < y.size(); ++j) x[i + j] -= q * y[j];
                };
                for (int i = len - 1; i >= 0; --i) {
                    mint q = f[m + i] * inv;
                    for (int j = 0; j < m; ++j) f[i + j] -= q * g[j];
                    subtract(c, a, i, q);
                    subtract(d, b, i, q);
                }
                f.v.resize(m);
                f.shrink();
            }
            swap(f, g);
        }
    };

    inline poly high(const poly& f, int shift) {
        return poly(vector<mint>(f.v.begin() + shift, f.v.end()));
    }

    inline Matrix half_gcd(poly f, poly g) {
        int middle = f.size() / 2;
        Matrix first;
        if (g.size() <= middle) return first;
        if (f.size() <= 64) {
            while (g.size() > middle) first.divide(f, g);
            return first;
        }
        first = half_gcd(high(f, middle), high(g, middle));
        first.apply(f, g);
        if (g.size() <= middle) return first;
        first.divide(f, g);
        if (g.size() <= middle) return first;
        int shift = 2 * middle - (f.size() - 1);
        return half_gcd(high(f, shift), high(g, shift)) * std::move(first);
    }
}

struct PolyExtGcd {
    poly gcd, x, y;
};

namespace poly_gcd_detail {
    inline PolyExtGcd solve(poly f, poly g) {
        if (g.size() == 0) return {std::move(f), poly(vector<mint>{1}), {}};
        auto [q, r] = f.divmod(g);
        f = {};
        PolyExtGcd result;
        if (r.size() <= g.size() / 2) {
            result = solve(std::move(g), std::move(r));
        } else {
            Matrix block = half_gcd(g, r);
            bool transformed = block.width() > Matrix::threshold;
            if (transformed) block = block.spectrum(g.size());
            auto apply = [&](poly& x, poly& y) {
                if (transformed) block.multiply_column(x, y);
                else block.apply(x, y);
            };
            apply(g, r);
            result = solve(std::move(g), std::move(r));
            swap(block.b, block.c);
            apply(result.x, result.y);
        }
        result.x -= q * result.y;
        swap(result.x, result.y);
        return result;
    }
}

inline PolyExtGcd poly_extgcd(poly f, poly g) {
    f.shrink();
    g.shrink();
    if (f.size() == 0 && g.size() == 0) return {};
    auto result = poly_gcd_detail::solve(std::move(f), std::move(g));
    mint scale = result.gcd.v.back().inv();
    result.gcd *= scale;
    result.x *= scale;
    result.y *= scale;
    return result;
}

inline optional<poly> poly_inv_mod(poly f, poly g) {
    g.shrink();
    assert(g.size() > 0);
    if (g.size() == 1) return poly();
    auto result = poly_extgcd(std::move(f), std::move(g));
    if (result.gcd.size() != 1) return nullopt;
    return std::move(result.x);
}

#endif

/**
 * @brief 多項式の拡張GCDと逆元
 */
