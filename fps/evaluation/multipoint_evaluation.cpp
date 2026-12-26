#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_MULTIPOINT_EVALUATION_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_MULTIPOINT_EVALUATION_CPP

#include "../internal/poly.cpp"

namespace multipoint_evaluation_detail {
inline constexpr int block_size = 16;

inline bool use_horner(int k, int m) {
    return k <= 64 || m <= 32 || 1LL * k * m <= 4096;
}

inline void horner(const mint *f, int k, const mint *xs, mint *ys, int n) {
    if (k < 2) {
        fill_n(ys, n, k ? f[0] : mint(0));
        return;
    }
    for (int i = 0, end; i < n; i = end) {
        end = i + min(block_size, n - i);
        for (int t = i; t < end; ++t) ys[t] = f[k - 1] * xs[t] + f[k - 2];
        for (int j = k - 3; j >= 0; --j)
            for (int t = i; t < end; ++t) ys[t] = ys[t] * xs[t] + f[j];
    }
}

inline vector<mint> horner(const poly &f, const vector<mint> &xs) {
    vector<mint> ys(xs.size());
    horner(f.v.data(), f.size(), xs.data(), ys.data(), xs.size());
    return ys;
}
}

class MultipointEvaluator {
    static constexpr int block_size = multipoint_evaluation_detail::block_size;
    vector<mint> xs;
    mutable vector<mint> inverse_weights;
    mutable vector<poly> prod;
    mutable poly root_inverse;
    mutable int n = 1;

    void build() const {
        if (!prod.empty()) return;
        int m = (int)xs.size();
        while (n * block_size < m) n <<= 1;
        prod.resize(2 * n);
        for (int l = 0; l < m; l += block_size) {
            int count = min(block_size, m - l);
            poly &p = prod[n + l / block_size];
            p.v.resize(count + 1);
            p[count] = 1;
            for (int j = 0; j < count; ++j) {
                mint x = xs[l + j];
                for (int k = count - j - 1; k < count; ++k) p[k] -= p[k + 1] * x;
            }
        }
        for (int i = n - 1; i >= 1; --i) {
            const poly &left = prod[i << 1], &right = prod[i << 1 | 1];
            prod[i] = right.v.empty() ? left : left * right;
        }
    }

    void remainders(const poly &f, mint *ys, int i, int l) const {
        int m = prod[i].size() - 1;
        if (f.size() > m) return remainders(f.mod(prod[i]), ys, i, l);
        if (min(f.size(), m) <= block_size)
            return multipoint_evaluation_detail::horner(f.v.data(), f.size(), xs.data() + l, ys + l, m);
        remainders(f, ys, i << 1, l);
        if (prod[i << 1 | 1].size()) remainders(f, ys, i << 1 | 1, l + prod[i << 1].size() - 1);
    }

    void transpose(int i, int begin, const poly &w, mint *ys) const {
        int count = w.size();
        if (count <= block_size) {
            mint rem[block_size];
            for (int j = 0; j < count; ++j) {
                rem[j] = w[j];
                for (int h = 1; j + h < count; ++h)
                    rem[j] += w[j + h] * prod[i][count - h];
            }
            return multipoint_evaluation_detail::horner(rem, count, xs.data() + begin, ys + begin, count);
        }
        int left = i << 1, right = left | 1;
        if (prod[right].v.empty()) return transpose(left, begin, w, ys);
        int length = 1;
        poly spectrum;
        if (prod[right].size() - 1 > NTT_NAIVE_MUL_MIN_DIM) {
            while (length < count) length <<= 1;
            spectrum = w.pre(length);
            ntt.transform(spectrum.v, 0);
        }
        auto project = [&](int child) {
            if (spectrum.v.empty()) return middle_product(prod[child], w);
            poly factor = prod[child].pre(length);
            ntt.transform(factor.v, 0);
            for (int j = 0; j < length; ++j) factor[j] *= spectrum[j];
            ntt.transform(factor.v, 1);
            int first = prod[child].size() - 1;
            mint inv = ntt_inv_size(length);
            poly result(count - first);
            for (int j = first; j < count; ++j) result[j - first] = factor[j] * inv;
            return result;
        };
        transpose(left, begin, project(right), ys);
        transpose(right, begin + prod[left].size() - 1, project(left), ys);
    }

    poly combine(int i, const vector<mint> &ys) const {
        if (i >= n) {
            int l = (i - n) * block_size, size = prod[i].size() - 1;
            poly res(size);
            for (int j = l; j < l + size; ++j) {
                mint v = ys[j] * inverse_weights[j], q = v;
                for (int k = size - 1; k > 0; --k) {
                    res[k] += q;
                    q = q * xs[j] + prod[i][k] * v;
                }
                res[0] += q;
            }
            return res;
        }
        poly left = combine(i << 1, ys);
        if (prod[i << 1 | 1].v.empty()) return left;
        poly right = combine(i << 1 | 1, ys);
        const poly &a = prod[i << 1], &b = prod[i << 1 | 1];
        if (right.size() <= NTT_NAIVE_MUL_MIN_DIM) {
            left *= b;
            right *= a;
            left += right;
            return left;
        }
        int count = left.size() + right.size(), length = 1;
        while (length < count) length <<= 1;
        left.v.resize(length);
        right.v.resize(length);
        poly factor = b.pre(length);
        ntt.transform(left.v, 0);
        ntt.transform(factor.v, 0);
        for (int j = 0; j < length; ++j) left[j] *= factor[j];
        factor.v.assign(a.v.begin(), a.v.end());
        factor.v.resize(length);
        ntt.transform(right.v, 0);
        ntt.transform(factor.v, 0);
        for (int j = 0; j < length; ++j) left[j] += right[j] * factor[j];
        ntt_ifft(left.v);
        left.v.resize(count);
        return left;
    }

public:
    explicit MultipointEvaluator(const vector<mint> &points) : xs(points) {}

    vector<mint> eval(const poly &f) const {
        int m = (int)xs.size(), k = f.size();
        if (multipoint_evaluation_detail::use_horner(k, m))
            return multipoint_evaluation_detail::horner(f, xs);
        while (k > 0 && f[k - 1] == mint(0)) --k;
        if (k < f.size()) return eval(f.pre(k));
        build();
        vector<mint> ys(m);
        if (min(k, m) < 1024 || 4LL * k < m || k > (1 << NTT::max_base) - m + 1) {
            remainders(f, ys.data(), 1, 0);
            return ys;
        }
        poly temporary;
        poly &inverse = k <= n * block_size ? root_inverse : temporary;
        if (inverse.size() < k) inverse = prod[1].rev().inv(k);
        poly weights = middle_product(inverse.rev(k), f.pre(k + m - 1));
        transpose(1, 0, weights, ys.data());
        return ys;
    }

    poly interpolate(const vector<mint> &ys) const {
        int m = (int)xs.size();
        assert(m == (int)ys.size());
        if (m < 2) return poly(ys);
        build();
        if (inverse_weights.empty()) {
            vector<mint> w = eval(prod[1].diff());
            vector<mint> prefix(m + 1, mint(1));
            for (int i = 0; i < m; ++i) prefix[i + 1] = prefix[i] * w[i];
            assert(prefix[m] != mint(0));
            mint inverse = prefix[m].inv();
            inverse_weights.resize(m);
            for (int i = m - 1; i >= 0; --i) {
                inverse_weights[i] = prefix[i] * inverse;
                inverse *= w[i];
            }
        }
        return combine(1, ys);
    }
};

inline vector<mint> poly::multipoint_eval(const vector<mint> &xs) const {
    int m = (int)xs.size();
    if (m == 0) return {};
    if (multipoint_evaluation_detail::use_horner(size(), m))
        return multipoint_evaluation_detail::horner(*this, xs);
    return MultipointEvaluator(xs).eval(*this);
}

#endif

/**
 * @brief 多点評価(Multipoint Evaluation)
 */
