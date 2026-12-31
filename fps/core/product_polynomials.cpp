#ifndef FIRIEXP_LIBRARY_FPS_CORE_PRODUCT_POLYNOMIALS_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_PRODUCT_POLYNOMIALS_CPP

#include "../internal/poly.cpp"

inline poly product_polynomials(vector<poly> factors, int degree_limit = -1) {
    assert(degree_limit >= -1);
    if (degree_limit == 0) return poly();
    mint constant_product = 1;
    constexpr int max_size = 1 << NTT::max_base;
    [[maybe_unused]] long long total_degree = 0;
    int shift = 0;
    for (auto &a : factors) {
        if (degree_limit >= 0) a.cut(degree_limit - shift);
        a.shrink();
        if (!a.size()) return poly();
        total_degree += a.size() - 1;
        assert(degree_limit >= 0 || total_degree < max_size);
        int z = 0;
        while (a[z] == mint(0)) ++z;
        shift += z;
        if (z + 1 == a.size()) {
            constant_product *= a[z];
            a = poly();
        } else if (z) a.v.erase(a.begin(), a.begin() + z);
    }
    int limit = degree_limit < 0 ? max_size : degree_limit - shift;
    struct Node {
        poly a;
        int degree = 0;
        mint lead;
        bool transformed = false;

        void restore() {
            if (!transformed) return;
            int n = a.size();
            ntt_ifft(a.v);
            a.v.resize(degree + 1);
            if (n == degree) {
                a[0] -= lead;
                a[n] = lead;
            }
            transformed = false;
        }
    };
    Node bins[NTT::max_base + 1];
    vector<mint> rotations[NTT::max_base];
    auto prepare = [&](Node &x, int n) {
        if (x.transformed && 2 * x.a.size() >= n) return;
        x.restore();
        x.a.v.resize(n);
        ntt.transform(x.a.v, 0);
        x.transformed = true;
    };
    auto odd = [&](Node &x, int half) {
        auto &v = x.a.v;
        if (x.a.size() > half) return v.data() + half;
        int k = NTT::ctz(half);
        auto &w = rotations[k];
        int width = min(half, 4096);
        if (w.empty()) {
            w.resize(width + 1);
            w[0] = ntt_inv_size(half);
            mint z = ntt.root_pow2(k + 1);
            for (int j = 1; j < width; j *= 2, z *= z)
                for (int i = 0; i < j; ++i) w[j + i] = w[i] * z;
            w[width] = z;
        }
        ntt.transform(v, 1);
        for (int i = 0; i < width; ++i) v[i] *= w[i];
        mint z = w[width];
        for (int j = width; j < half; j += width, z *= w[width])
            for (int i = 0; i < width; ++i) v[j + i] *= w[i] * z;
        if (x.degree == half) v[0] -= x.lead + x.lead;
        ntt.transform(v, 0);
        return v.data();
    };
    auto merge = [&](Node &x, Node &y) {
        assert(1LL * x.degree + y.degree <= max_size);
        int d = x.degree + y.degree;
        if (d <= 32 || min(x.degree, y.degree) < 8) {
            x.restore();
            y.restore();
            x.a *= y.a;
        } else {
            int n = 1;
            while (n < d) n <<= 1;
            prepare(x, n);
            prepare(y, n);
            if (x.a.size() == n && y.a.size() == n) {
                for (int i = 0; i < n; ++i) x.a[i] *= y.a[i];
            } else {
                int m = n / 2;
                vector<mint> result(n);
                for (int i = 0; i < m; ++i) result[i] = x.a[i] * y.a[i];
                auto a = odd(x, m), b = odd(y, m);
                for (int i = 0; i < m; ++i) result[i + m] = a[i] * b[i];
                x.a.v = std::move(result);
            }
        }
        x.degree = d;
        x.lead *= y.lead;
        y = {};
        if (d >= limit) {
            x.restore();
            x.a.cut(limit);
            x.degree = limit - 1;
            x.lead = x.a.v.back();
        }
    };
    auto push = [&](poly a) {
        int k = 0;
        int d = a.size() - 1;
        mint lead = a[d];
        Node x{std::move(a), d, lead};
        while (k < NTT::max_base && (1 << k) < x.degree) ++k;
        while (true) {
            if (k < NTT::max_base && bins[k + 1].degree &&
                x.degree + bins[k + 1].degree <= (2 << k)) ++k;
            if (!bins[k].degree) break;
            merge(x, bins[k]);
            if ((1 << k) < x.degree) ++k;
        }
        bins[k] = std::move(x);
    };
    constexpr int block = 32;
    static_assert(~0ULL / (ntt_mod - 1) / (ntt_mod - 1) >= block / 2 + 1);
    mint buffer[block + 1];
    int size = 0;
    auto flush = [&]() {
        if (size) push(poly(vector<mint>(buffer, buffer + size)));
        size = 0;
    };
    for (auto &f : factors) {
        if (!f.size()) continue;
        poly a = std::move(f);
        if (a.size() > limit) {
            a.cut(limit).shrink();
            if (a.size() == 1) {
                constant_product *= a[0];
                continue;
            }
        }
        if (a.size() > block) {
            push(std::move(a));
            continue;
        }
        if (size + a.size() > block + 2) flush();
        if (!size) {
            size = a.size();
            copy(a.begin(), a.end(), buffer);
            continue;
        }
        int end = min(limit, size + a.size() - 1);
        if (a.size() == 2) {
            if (end > size) buffer[size] = buffer[size - 1] * a[1];
            for (int j = size - 1; j > 0; --j)
                buffer[j] = mint::raw((1ULL * buffer[j].val * a[0].val +
                                       1ULL * buffer[j - 1].val * a[1].val) % ntt_mod);
            buffer[0] *= a[0];
        } else {
            unsigned long long sums[block + 1]{};
            for (int i = 0; i < a.size(); ++i)
                for (int j = 0; j < size; ++j) sums[i + j] += 1ULL * a[i].val * buffer[j].val;
            for (int j = 0; j < end; ++j) buffer[j] = mint::raw(sums[j] % ntt_mod);
        }
        size = end;
    }
    flush();
    Node acc;
    for (auto &b : bins) if (b.degree) {
        if (acc.degree) merge(acc, b);
        else acc = std::move(b);
    }
    acc.restore();
    poly result = std::move(acc.a);
    if (degree_limit >= 0) result.shrink();
    if (!result.size()) result.v.push_back(constant_product);
    else if (constant_product != mint(1)) result *= constant_product;
    if (shift) result.v.insert(result.v.begin(), shift, mint(0));
    return result;
}

#endif

/**
 * @brief 多項式列の積
 */
