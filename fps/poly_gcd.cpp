#ifndef FIRIEXP_LIBRARY_FPS_POLY_GCD_CPP
#define FIRIEXP_LIBRARY_FPS_POLY_GCD_CPP

#include "ntt.cpp"

namespace poly_gcd_detail {
    struct Matrix {
        poly a{vector<mint>{1}}, b, c, d{vector<mint>{1}};

        static poly dot(const poly& a, const poly& b, const poly& x, const poly& y) {
            poly result = a * x;
            result += b * y;
            result.shrink();
            return result;
        }

        void apply(poly& f, poly& g) const {
            poly next = dot(a, b, f, g);
            g = dot(c, d, f, g);
            f = move(next);
        }

        Matrix operator*(const Matrix& r) const {
            return {dot(a, b, r.a, r.c), dot(a, b, r.b, r.d),
                    dot(c, d, r.a, r.c), dot(c, d, r.b, r.d)};
        }

        void divide(poly& f, poly& g) {
            auto [q, remainder] = f.divmod(g);
            f = move(g);
            g = move(remainder);
            swap(a, c);
            swap(b, d);
            c -= q * a;
            d -= q * b;
        }
    };

    poly high(const poly& f, int shift) {
        return poly(vector<mint>(f.v.begin() + shift, f.v.end()));
    }

    Matrix half_gcd(poly f, poly g) {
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
        return half_gcd(high(f, shift), high(g, shift)) * first;
    }
}

struct PolyExtGcd {
    poly gcd, x, y;
};

PolyExtGcd poly_extgcd(poly f, poly g) {
    f.shrink();
    g.shrink();
    poly_gcd_detail::Matrix bezout;
    while (g.size()) {
        bezout.divide(f, g);
        if (g.size() > f.size() / 2) {
            auto block = poly_gcd_detail::half_gcd(f, g);
            block.apply(f, g);
            bezout = block * bezout;
        }
    }
    if (f.size() == 0) return {};
    mint scale = f.v.back().inv();
    for (poly* p : {&f, &bezout.a, &bezout.b}) {
        for (auto& value : p->v) value *= scale;
    }
    return {move(f), move(bezout.a), move(bezout.b)};
}

optional<poly> poly_inv_mod(poly f, poly g) {
    g.shrink();
    assert(g.size() > 0);
    if (g.size() == 1) return poly();
    auto result = poly_extgcd(move(f), move(g));
    if (result.gcd.size() != 1) return nullopt;
    return move(result.x);
}

#endif

/**
 * @brief 多項式の拡張GCDと逆元
 */
