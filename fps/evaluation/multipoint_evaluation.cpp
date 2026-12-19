#ifndef FIRIEXP_LIBRARY_FPS_EVALUATION_MULTIPOINT_EVALUATION_CPP
#define FIRIEXP_LIBRARY_FPS_EVALUATION_MULTIPOINT_EVALUATION_CPP

#include "../core/ntt.cpp"

namespace multipoint_evaluation_detail {
bool use_horner(int coefficients, int points) {
    return coefficients <= 16 || points <= 16 || 1LL * coefficients * points <= 4096;
}

vector<mint> horner(const poly &f, const vector<mint> &xs) {
    vector<mint> ys(xs.size());
    if (f.v.empty()) return ys;
    for (int i = 0; i < (int)xs.size(); ++i) {
        mint value = f.v.back();
        for (int j = f.size() - 2; j >= 0; --j) value = value * xs[i] + f[j];
        ys[i] = value;
    }
    return ys;
}

vector<mint> evaluate_remainders(const poly &f, const vector<poly> &prod, const vector<mint> &xs) {
    int n = (int)prod.size() / 2;
    int m = (int)xs.size();
    vector<mint> ys(m);
    auto visit = [&](auto &&self, int i, int l, int r, const poly &rem) -> void {
        if (rem.size() >= prod[i].size()) {
            self(self, i, l, r, rem.mod(prod[i]));
            return;
        }
        if (rem.size() <= 16 || r - l <= 16) {
            for (int j = l; j < min(r, m); ++j) ys[j] = rem.eval(xs[j]);
            return;
        }
        int mid = (l + r) / 2;
        self(self, i << 1, l, mid, rem);
        if (mid < m) self(self, i << 1 | 1, mid, r, rem);
    };
    visit(visit, 1, 0, n, f);
    return ys;
}
}

class MultipointEvaluator {
    vector<mint> xs;
    mutable vector<mint> inverse_weights;
    mutable vector<poly> prod;
    mutable poly root_inverse;
    mutable int n = 1;

    void build() const {
        if (!prod.empty()) return;
        int m = (int)xs.size();
        while (n < m) n <<= 1;
        prod.resize(2 * n);
        for (int i = 0; i < m; ++i) prod[n + i] = poly(vector<mint>{-xs[i], mint(1)});
        for (int i = n - 1; i >= 1; --i) {
            const poly &left = prod[i << 1], &right = prod[i << 1 | 1];
            if (right.v.empty()) prod[i] = left;
            else if (left.size() == right.size() && left.size() > 49) {
                int length = 2 * (left.size() - 1);
                poly a = left.pre(length + 1), b = right.pre(length);
                a.v.pop_back();
                ntt.transform(a.v, 0);
                ntt.transform(b.v, 0);
                for (int j = 0; j < length; ++j) a[j] *= b[j];
                ntt_ifft(a.v);
                a[0] -= 1;
                a.v.push_back(1);
                prod[i] = move(a);
            } else prod[i] = left * right;
        }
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
        constexpr int max_transform = 1 << __builtin_ctz(ntt_mod - 1);
        if (min(k, m) < 1024 || 4LL * k < m || k > max_transform - m + 1)
            return multipoint_evaluation_detail::evaluate_remainders(f, prod, xs);
        poly temporary;
        poly &inverse = k <= n ? root_inverse : temporary;
        if (inverse.size() < k) inverse = prod[1].rev().inv(k);
        poly weights = middle_product(inverse.rev(k), f.pre(k + m - 1));
        vector<mint> ys(m);
        auto visit = [&](auto &&self, int i, int begin, const poly &w) -> void {
            int count = w.size();
            if (count <= 16) {
                mint rem[16];
                for (int j = 0; j < count; ++j) {
                    rem[j] = w[j];
                    for (int h = 1; j + h < count; ++h)
                        rem[j] += w[j + h] * prod[i][count - h];
                }
                for (int j = begin; j < begin + count; ++j) {
                    mint value = 0;
                    for (int h = count - 1; h >= 0; --h) value = value * xs[j] + rem[h];
                    ys[j] = value;
                }
                return;
            }
            int left = i << 1, right = left | 1;
            if (prod[right].v.empty()) {
                self(self, left, begin, w);
                return;
            }
            if (min(prod[left].size(), prod[right].size()) > 49) {
                int length = 1;
                while (length < count) length <<= 1;
                poly spectrum = w.pre(length);
                ntt.transform(spectrum.v, 0);
                auto project = [&](int child) {
                    poly factor = prod[child].pre(length);
                    ntt.transform(factor.v, 0);
                    for (int j = 0; j < length; ++j) factor[j] *= spectrum[j];
                    ntt_ifft(factor.v);
                    int first = prod[child].size() - 1;
                    poly result(count - first);
                    for (int j = first; j < count; ++j) result[j - first] = factor[j];
                    return result;
                };
                self(self, left, begin, project(right));
                self(self, right, begin + prod[left].size() - 1, project(left));
                return;
            }
            self(self, left, begin, middle_product(prod[right], w));
            self(self, right, begin + prod[left].size() - 1, middle_product(prod[left], w));
        };
        visit(visit, 1, 0, weights);
        return ys;
    }

    poly interpolate(const vector<mint> &ys) const {
        int m = (int)xs.size();
        assert(m == (int)ys.size());
        if (m == 0) return poly();
        if (m == 1) return poly(vector<mint>{ys[0]});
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
        auto interpolate = [&](auto &&self, int i) -> poly {
            if (i >= n) return poly(vector<mint>{ys[i - n] * inverse_weights[i - n]});
            poly left = self(self, i << 1);
            if (prod[i << 1 | 1].v.empty()) return left;
            poly right = self(self, i << 1 | 1);
            const poly &a = prod[i << 1], &b = prod[i << 1 | 1];
            if (min(left.size(), right.size()) <= 48) {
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
        };
        return interpolate(interpolate, 1);
    }
};

vector<mint> poly::multipoint_eval(const vector<mint> &xs) const {
    int m = (int)xs.size();
    if (m == 0) return {};
    if (size() == 0) return vector<mint>(m, mint(0));
    if (multipoint_evaluation_detail::use_horner(size(), m))
        return multipoint_evaluation_detail::horner(*this, xs);
    return MultipointEvaluator(xs).eval(*this);
}

#endif

/**
 * @brief 多点評価(Multipoint Evaluation)
 */
