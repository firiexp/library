#ifndef FIRIEXP_LIBRARY_FPS_INTERNAL_POLY_CPP
#define FIRIEXP_LIBRARY_FPS_INTERNAL_POLY_CPP

#include "ntt_base.cpp"

#ifndef NTT_NAIVE_MUL_THRESHOLD
#define NTT_NAIVE_MUL_THRESHOLD (ntt_mod < (1U << 30) && NTT::max_base >= 6 && FIRIEXP_SIMD_HAS_AVX2() ? 832 : 3072)
#endif
#ifndef NTT_NAIVE_MUL_MIN_DIM
#define NTT_NAIVE_MUL_MIN_DIM 48
#endif
#ifndef NTT_NAIVE_MUL_SHORT_DIM
#define NTT_NAIVE_MUL_SHORT_DIM 16
#endif

struct poly {
private:
    using Ref = const poly &;

public:
    friend void firiexp_ntt(poly &a, bool inverse) {
        if (inverse) ntt_ifft(a.v);
        else ntt.transform(a.v, 0);
    }

    vector<mint> v;
    poly() = default;
    explicit poly(int n) : v((assert(n >= 0), n)) {}
    explicit poly(vector<mint> vv) : v(std::move(vv)) {}
    poly(initializer_list<mint> il) : v(il) {}
    int size() const { return v.size(); }
    auto begin() { return v.begin(); }
    auto end() { return v.end(); }
    auto begin() const { return v.begin(); }
    auto end() const { return v.end(); }
    void shrink() {
        while (!v.empty() && v.back() == mint(0)) v.pop_back();
    }
    poly& cut(int len) & {
        assert(len >= 0);
        if (len < size()) v.resize(len);
        return *this;
    }
    poly cut(int len) && {
        cut(len);
        return std::move(*this);
    }
    mint& operator[](int i) { assert(0 <= i && i < size()); return v[i]; }
    const mint& operator[](int i) const { assert(0 <= i && i < size()); return v[i]; }
    poly& operator+=(Ref a) {
        v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) v[i] += a.v[i];
        return *this;
    }
    poly &operator+=(const mint &r) {
        if (v.empty()) v.resize(1);
        v[0] += r;
        return *this;
    }
    poly& operator-=(mint scalar) {
        return *this += -scalar;
    }
    poly& operator-=(Ref a) {
        v.resize(max(size(), a.size()));
        for (int i = 0; i < a.size(); ++i) v[i] -= a.v[i];
        return *this;
    }
    poly& operator*=(mint scalar) {
        for (auto &x : v) x *= scalar;
        return *this;
    }
    poly& operator*=(Ref a) { return multiply(*this, a); }

private:
    int precision(int deg) const {
        if (deg == -1) deg = size();
        assert(0 <= deg && deg <= (1 << NTT::max_base));
        return deg;
    }

    poly& multiply(Ref a, Ref b) {
        int n = a.size(), m = b.size();
        if (n == 0 || m == 0) {
            v.clear();
            return *this;
        }
        if (n == 1 || m == 1) {
            mint scalar = n == 1 ? a[0] : b[0];
            Ref src = n == 1 ? b : a;
            if (this != &src) v = vector<mint>(src.v);
            return *this *= scalar;
        }
        assert(n <= numeric_limits<int>::max() - (m - 1));
        if (use_naive_mul(n, m)) return *this = a.naive_mul(b);
        int length = n + (m - 1);
        int degree = length - 1;
        if ((degree & (degree - 1)) == 0) {
            assert(degree <= (1 << NTT::max_base));
            mint high = a.v.back() * b.v.back();
            v.reserve(length);
            multiply_ntt_unscaled(a, b, degree);
            *this *= ntt_inv_size(degree);
            v[0] -= high;
            v.push_back(high);
            return *this;
        }
        multiply_ntt_unscaled(a, b, length);
        mint iz = ntt_inv_size(size());
        v.resize(length);
        return *this *= iz;
    }

    friend poly middle_product(poly left, Ref right) {
        int first = left.size() - 1, end = right.size();
        assert(0 <= first && first < end);
        if (first == 0) return right * left[0];
        if (use_naive_mul(left.size(), end)) return left.naive_mul<true>(right);
        left.multiply_ntt_unscaled(left, right, end);
        mint iz = ntt_inv_size(left.size());
        poly result(end - first);
        for (int i = first; i < end; ++i) result[i - first] = left[i] * iz;
        return result;
    }

    static bool use_naive_mul(int n, int m) {
        return min(n, m) <= NTT_NAIVE_MUL_SHORT_DIM ||
               (min(n, m) <= NTT_NAIVE_MUL_MIN_DIM && 1LL * n * m <= NTT_NAIVE_MUL_THRESHOLD);
    }

    static constexpr ull bound = ntt_mod - 1;
    static constexpr int batch = min(64ULL, (~0ULL - bound) / bound / bound);

    static mint dot(const mint *a, const mint *b, int n) {
        ull sum = 0;
        int i = 0;
        while (n - i > batch) {
            for (int j = 0; j < batch; ++j, ++i) sum += 1ULL * a[i].val * b[-i].val;
            sum %= ntt_mod;
        }
        for (; i < n; ++i) sum += 1ULL * a[i].val * b[-i].val;
        return mint::raw(sum % ntt_mod);
    }

    template<bool middle = false>
    poly naive_mul(Ref b) const {
        int n = size(), m = b.size();
        int first = middle ? n - 1 : 0, end = middle ? m : n + (m - 1);
        poly result(end - first);
        if constexpr (!middle) {
            result[0] = v[0] * b[0];
            result.v.back() = v.back() * b.v.back();
        }
        if (min(n, m) == 2) {
            const mint *x = n == 2 ? v.data() : b.v.data();
            const mint *y = n == 2 ? b.v.data() : v.data();
            for (int i = 1; i < max(n, m); ++i)
                result[i - first] = mint::raw((1ULL * x[0].val * y[i].val + 1ULL * x[1].val * y[i - 1].val) % ntt_mod);
            return result;
        }
        for (int i = middle ? first : 1; i < (middle ? end : end - 1); ++i) {
            int j = max(0, i + 1 - m);
            result[i - first] = dot(&v[j], &b[i - j], min(i + 1, n) - j);
        }
        return result;
    }

    static const mint *reciprocals(int n) {
        assert(0 <= n && n < ntt_mod);
        static thread_local vector<mint> invs{0, 1};
        int old = invs.size();
        if (old <= n) {
            invs.resize(n + 1);
            for (int i = old; i <= n; ++i) invs[i] = mint::raw(ntt_mod - ntt_mod / i) * invs[ntt_mod % i];
        }
        return invs.data();
    }

    enum Series { Inverse, Exponential, Power };
    static constexpr int seed_size = 32;

    template<Series op>
    bool sparse(poly &result, int deg, int lead = 0, ll k = 0) const {
        constexpr int limit = op == Exponential ? seed_size : 16;
        struct Term { int d; unsigned weight; };
        Term terms[limit];
        unsigned value[op == Power ? limit : 1];
        int count = 0, stride = 0;
        for (int i = 1; i < min(size() - lead, deg); ++i) if (v[lead + i].val) {
            if (count == limit) return false;
            terms[count++] = {i, v[lead + i].val};
            if (stride != 1) stride = std::gcd(stride, i);
        }
        if constexpr (op == Exponential) result.v.resize(deg);
        mint *a = result.v.data() + result.size() - deg;
        if constexpr (op == Exponential) a[0] = 1;
        if constexpr (op == Power) a[0] = v[lead].pow(k);
        if (!count) return true;
        mint scale;
        if constexpr (op == Power) scale = v[lead].inv();
        for (int j = 0; j < count; ++j) {
            auto &t = terms[j];
            mint w = mint::raw(t.weight);
            if constexpr (op == Inverse) w *= -a[0];
            else {
                if constexpr (op == Power) {
                    w *= scale;
                    value[j] = w.val;
                    w *= mint(k) + 1;
                }
                w *= mint::raw(stride == 1 ? t.d : t.d / stride);
            }
            t.weight = w.val;
        }
        const mint *invs = op == Inverse ? nullptr : reciprocals((deg - 1) / stride);
        int index = terms[0].d / stride;
        for (int active = 1; active <= count; ++active) {
            int end = active == count ? deg : terms[active].d;
            if (op != Inverse && active <= min(batch, 6)) {
                for (int i = terms[active - 1].d; i < end; i += stride, ++index) {
                    ull sum = 0;
                    for (int j = 0; j < active; ++j) {
                        mint w = mint::raw(terms[j].weight) * invs[index];
                        if constexpr (op == Power) w -= mint::raw(value[j]);
                        sum += 1ULL * w.val * a[i - terms[j].d].val;
                    }
                    a[i] = mint::raw(sum % ntt_mod);
                }
                continue;
            }
            for (int i = terms[active - 1].d; i < end; i += stride, ++index) {
                ull sum = 0, sub = 0;
                auto add = [&](int j) {
                    ull x = a[i - terms[j].d].val;
                    sum += terms[j].weight * x;
                    if constexpr (op == Power) sub += value[j] * x;
                };
                constexpr int defer_first = op != Power;
                int j = defer_first;
                if constexpr (limit > batch) while (active - j + defer_first > batch) {
                    for (int z = 0; z < batch; ++z) add(j++);
                    sum %= ntt_mod;
                    if constexpr (op == Power) sub %= ntt_mod;
                    if constexpr (limit <= 2 * batch) break;
                }
                for (; j < active; ++j) add(j);
                if constexpr (defer_first) add(0);
                a[i] = mint::raw(sum % ntt_mod);
                if constexpr (op != Inverse) a[i] *= invs[index];
                if constexpr (op == Power) a[i] -= mint::raw(sub % ntt_mod);
            }
        }
        return true;
    }

    void multiply_ntt_unscaled(Ref a, Ref b, int length) {
        assert(length <= (1 << NTT::max_base));
        int sz = 1;
        while (sz < length) sz <<= 1;
        v.resize(sz);
        if (this != &a) copy(a.v.begin(), a.v.end(), v.begin());
        ntt.transform(v, 0);
        if (&a == &b) {
            for (auto &x : v) x *= x;
        } else {
            static thread_local vector<mint> t;
            t.resize(sz);
            fill(copy(b.v.begin(), b.v.end(), t.begin()), t.end(), mint(0));
            ntt.transform(t, 0);
            for (int i = 0; i < sz; ++i) v[i] *= t[i];
        }
        ntt.transform(v, 1);
    }

public:
    poly operator+(Ref g) const { poly f(*this); f += g; return f; }
    poly operator+(const mint &x) const { poly f(*this); f += x; return f; }
    poly operator-() const {
        poly ret(*this);
        for (auto &x : ret.v) x = -x;
        return ret;
    }
    poly operator-(mint x) const { return *this + (-x); }
    poly operator-(Ref g) const { poly f(*this); f -= g; return f; }
    friend poly operator*(poly f, mint x) { f *= x; return f; }
    friend poly operator*(mint x, poly f) { f *= x; return f; }
    poly operator*(Ref a) const {
        poly ret;
        ret.multiply(*this, a);
        return ret;
    }
    poly rev(int deg = -1) const {
        assert(deg >= -1);
        poly ret(*this);
        if (deg != -1) ret.v.resize(deg);
        reverse(ret.v.begin(), ret.v.end());
        return ret;
    }

    pair<poly, poly> divmod(Ref a) const {
        poly f(*this), g(a);
        f.shrink();
        g.shrink();
        assert(!g.v.empty());
        if (f.size() < g.size()) return {poly(), f};
        int need = f.size() - g.size() + 1;
        if (min(g.size(), need) <= 16 || 1LL * g.size() * need <= 4096) {
            poly q(need);
            mint inv_lead = g.v.back() == mint(1) ? mint(1) : g.v.back().inv();
            for (int i = need - 1; i >= 0; --i) {
                mint c = f[i + g.size() - 1] * inv_lead;
                q[i] = c;
                for (int j = 0; j + 1 < g.size(); ++j) f[i + j] -= c * g[j];
            }
            f.v.resize(g.size() - 1);
            f.shrink();
            return {std::move(q), std::move(f)};
        }
        poly q = (f.rev().pre(need) * g.rev().inv(need)).cut(need).rev();
        f -= g * q;
        f.v.resize(g.size() - 1);
        f.shrink();
        return {std::move(q), std::move(f)};
    }

    poly mod(Ref a) const {
        return divmod(a).second;
    }
    poly& operator/=(Ref a) { return *this = divmod(a).first; }
    poly& operator%=(Ref a) { return *this = divmod(a).second; }
    poly operator/(Ref a) const { return divmod(a).first; }
    poly operator%(Ref a) const { return divmod(a).second; }

    mint eval(mint x) const {
        mint y = 0;
        for (int i = size() - 1; i >= 0; --i) y = y * x + v[i];
        return y;
    }

    poly pre(int sz) const {
        assert(sz >= 0);
        poly ret(sz);
        copy_n(v.begin(), min(sz, size()), ret.v.begin());
        return ret;
    }

    poly diff() const {
        poly ret(max(0, size() - 1));
        for (int i = 1; i < size(); ++i) ret[i - 1] = v[i] * mint(i);
        return ret;
    }

    poly integral() const {
        int n = size();
        const mint *invs = reciprocals(n);
        poly ret(n + 1);
        for (int i = 0; i < n; i++) ret[i + 1] = v[i] * invs[i + 1];
        return ret;
    }

    poly inv(int deg = -1) const {
        assert(!v.empty() && v[0] != mint(0));
        deg = precision(deg);
        if (deg == 0) return poly();
        poly res(deg);
        res[0] = v[0].inv();
        if (sparse<Inverse>(res, deg)) return res;
        int seed = min(deg, seed_size);
        for (int i = 1; i < seed; ++i) res[i] = -res[0] * dot(&v[1], &res[i - 1], min(i, size() - 1));
        if (seed == deg) return res;
        vector<mint> f, g;
        int length = 1;
        while (length < deg) length <<= 1;
        f.reserve(length);
        g.reserve(length);
        for (int d = seed; d < deg; d <<= 1) {
            int rest = deg - d;
            int len = d >= 64 && rest <= d / 4 ? d : 2 * d;
            f.assign(len, mint(0));
            g.resize(len);
            copy_n(v.begin(), min(size(), len), f.begin());
            copy_n(res.v.begin(), d, g.begin());
            ntt.transform(f, 0);
            ntt.transform(g, 0);
            for (int i = 0; i < len; ++i) f[i] *= g[i];
            if (len == d) {
                ntt_ifft(f);
                f[0] -= 1;
                poly high(rest), low = res.pre(rest);
                for (int i = 0; i < rest && i + d < size(); ++i) high[i] = v[i + d];
                high *= low;
                high.v.resize(rest);
                for (int i = 0; i < rest; ++i) high[i] += f[i];
                high *= low;
                for (int i = 0; i < rest; ++i) res[d + i] = -high[i];
                return res;
            }
            ntt.transform(f, 1);
            fill(f.begin(), f.begin() + d, mint(0));
            ntt.transform(f, 0);
            for (int i = 0; i < len; ++i) f[i] *= g[i];
            ntt.transform(f, 1);
            mint scale = ntt_inv_size(2 * d);
            scale *= -scale;
            for (int i = d; i < min(2 * d, deg); ++i) res[i] = f[i] * scale;
        }
        return res;
    }

    poly log(int deg = -1) const;
    poly exp(int deg = -1) const;
    poly pow(long long k, int deg = -1) const;
    poly sqrt(int deg = -1) const;
    vector<mint> multipoint_eval(const vector<mint> &xs) const;
};

#endif

/**
 * @brief 多項式の基本演算
 */
