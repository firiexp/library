#ifndef FIRIEXP_LIBRARY_STRING_AUTOMATON_COUNT_WORDS_CPP
#define FIRIEXP_LIBRARY_STRING_AUTOMATON_COUNT_WORDS_CPP

#include "../internal/dfa_table.cpp"
#include "../../fps/internal/ntt_base.cpp"
#include "../../fps/recurrence/berlekamp_massey.cpp"

template<int W>
class DFAWordCounter {
    using Wide = unsigned long long;
    static constexpr size_t cache_bytes = 1 << 20;
    static constexpr int direct_limit = min(24ULL, ~0ULL / (ntt_mod - 1) / (ntt_mod - 1) - 1);
    vector<mint> seq, p, q, twist, reciprocal;
    mutable vector<vector<mint>> powers;
    mutable bool queried = false;
    mint ratio = 0, lead = 0;
    int offset = 0;

    bool forward(const DFA<W>& a, int r, ll terms) {
        int s = a.next.size();
        if (W > numeric_limits<Wide>::max() / (ntt_mod - 1) / r) return false;
        vector<Wide> next(s);
        vector<pair<int, unsigned>> active{{a.initial, 1}}, first;
        vector<int> touched;
        seq.emplace_back(bool(a.accept[a.initial]));
        int dense = 0;
        for (ll len = 1; len < terms && !active.empty(); ++len) {
            dense = active.size() * 4 >= size_t(r) ? dense + 1 : 0;
            if (dense == 3 && len * 2 < terms) return false;
            touched.clear();
            bool sparse = active.size() * W < size_t(s);
            if (sparse) {
                for (auto [v, x] : active)
                    for (int to : a.next[v]) {
                        assert(-1 <= to && to < s);
                        if (to >= 0) {
                            if (!next[to]) touched.push_back(to);
                            next[to] += x;
                        }
                    }
            } else {
                for (auto [v, x] : active)
                    for (int to : a.next[v]) {
                        assert(-1 <= to && to < s);
                        if (to >= 0) next[to] += x;
                    }
            }
            active.clear();
            Wide total = 0;
            auto finish = [&](int v) {
                unsigned x = next[v] % ntt_mod;
                next[v] = 0;
                if (x) active.emplace_back(v, x);
                if (a.accept[v]) total += x;
            };
            if (sparse) for (int v : touched) finish(v);
            else for (int v = 0; v < s; ++v) finish(v);
            if (len == 1) first = active;
            else if (!active.empty() && active.size() == first.size()) {
                auto x = first[0].second, y = active[0].second;
                size_t j = 0;
                while (j < first.size() && first[j].first == active[j].first &&
                       Wide(x) * active[j].second % ntt_mod == Wide(y) * first[j].second % ntt_mod) ++j;
                if (j == first.size()) {
                    ratio = mint::raw(y) / mint::raw(x);
                    offset = 1;
                    break;
                }
            }
            seq.push_back(mint::raw(total % ntt_mod));
        }
        return true;
    }

    void backward(const DFA<W>& a, const vector<int>& order, ll terms) {
        int s = a.next.size(), r = order.size();
        vector<unsigned> dp(s + 1), next(s + 1);
        for (int v : order) dp[v + 1] = bool(a.accept[v]);
        vector<size_t> start;
        vector<pair<int, int>> edges;
        if (W > 4 && terms > 32) {
            start.push_back(0);
            for (int v : order) {
                for (int to : a.next[v]) {
                    assert(-1 <= to && to < s);
                    if (to >= 0 && !next[to + 1]++) edges.emplace_back(to + 1, 0);
                }
                for (size_t j = start.back(); j < edges.size(); ++j)
                    edges[j].second = exchange(next[edges[j].first], 0);
                start.push_back(edges.size());
                if (start.size() == 17 && edges.size() > 8ULL * W) break;
            }
            if (start.size() != size_t(r) + 1 || edges.size() * 2 > 1ULL * r * W) start.clear();
        }
        seq.clear();
        for (ll len = 0; ; ++len) {
            seq.push_back(mint::raw(dp[a.initial + 1]));
            if (len + 1 == terms) break;
            if (start.empty()) {
                for (int v : order) {
                    Wide value = 0;
                    for (int to : a.next[v]) {
                        assert(-1 <= to && to < s);
                        value += dp[to + 1];
                    }
                    next[v + 1] = value % ntt_mod;
                }
            } else {
                for (int i = 0; i < r; ++i) {
                    Wide value = 0;
                    for (size_t j = start[i]; j < start[i + 1]; ++j)
                        value += Wide(dp[edges[j].first]) * edges[j].second;
                    next[order[i] + 1] = value % ntt_mod;
                }
            }
            dp.swap(next);
        }
    }

    bool trace(const DFA<W>& a, vector<int>& order) {
        order.push_back(a.initial);
        vector<char> seen(a.next.size());
        seen[a.initial] = 1;
        bool accept = false, path = true;
        mint product = 1;
        int degree = -1;
        for (size_t i = 0; i < order.size(); ++i) {
            int v = order[i], d = 0, dest = -1;
            accept |= bool(a.accept[v]);
            for (int to : a.next[v]) {
                assert(-1 <= to && to < int(a.next.size()));
                if (to >= 0) {
                    if (d && dest != to) path = false;
                    dest = to;
                    ++d;
                    if (!exchange(seen[to], 1)) order.push_back(to);
                }
            }
            if (path) {
                seq.push_back(product);
                product *= d;
                if (!product.val || i + 1 == order.size()) {
                    if (product.val) {
                        offset = find(order.begin(), order.end(), dest) - order.begin();
                        ratio = product / seq[offset];
                    }
                    for (size_t j = 0; j <= i; ++j)
                        if (!a.accept[order[j]]) seq[j] = 0;
                    return true;
                }
            }
            if (i == 0) degree = d;
            if (!a.accept[v] || degree != d) degree = -1;
        }
        seq.clear();
        if (!accept) return true;
        if (degree < 0) return false;
        seq.emplace_back(1);
        ratio = degree;
        return true;
    }

    DFAWordCounter(const DFA<W>& a, ll n) {
        if (a.initial == -1) return;
        assert(a.next.size() == a.accept.size() && a.next.size() < size_t(numeric_limits<int>::max()));
        int s = a.next.size();
        assert(0 <= a.initial && a.initial < s);
        if (none_of(a.accept.begin(), a.accept.end(), [](char x) { return x; })) return;
        vector<int> order;
        if (n >= 2LL * s && trace(a, order)) return;
        int r = order.empty() ? s : int(order.size());
        ll terms = min(n, 2LL * r - 1) + 1;
        seq.reserve(terms);
        if (!forward(a, r, terms)) {
            if (r == s) {
                order.resize(s);
                iota(order.begin(), order.end(), 0);
            }
            backward(a, order, terms);
        }
        if (ll(seq.size()) < 2LL * r || n < terms) return;
        auto c = berlekamp_massey(seq);
        int k = c.size();
        if (!k) return;
        if (k == 1) {
            offset = seq.size() - 1;
            ratio = c[0];
            return;
        }
        if (k <= direct_limit) {
            q.resize(k + 1);
            q[0] = 1;
            for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
            p.assign(seq.begin(), seq.begin() + k);
            for (int i = k - 1; i > 0; --i)
                for (int j = 1; j <= i; ++j) p[i] += p[i - j] * q[j];
            return;
        }
        assert(k < (1 << (NTT::max_base - 1)));
        int m = 1, h = 0;
        while (m < k) m <<= 1, ++h;
        if (m == k) lead = -c.back();
        p.resize(2 * m);
        q.resize(2 * m);
        q[0] = 1;
        for (int i = 0; i < k; ++i) q[i + 1] = -c[i];
        copy_n(seq.begin(), k, p.begin());
        ntt.transform(q, 0);
        ntt.transform(p, 0);
        for (int i = 0; i < 2 * m; ++i) p[i] *= q[i];
        ntt_ifft(p);
        fill(p.begin() + k, p.end(), mint(0));
        ntt.transform(p, 0);
        twist.resize(m);
        reciprocal.resize(m);
        twist[0] = ntt.inv_size(m);
        reciprocal[0] = 1;
        for (int w = 1, j = 0; w < m; w <<= 1, ++j) {
            mint a = ntt.root_pow2(h + 1 - j), b = ntt.iroot_pow2(j + 2);
            for (int i = 0; i < w; ++i) {
                twist[w + i] = twist[i] * a;
                reciprocal[w + i] = reciprocal[i] * b;
            }
        }
    }

    mint small_term(ll n) const {
        int k = p.size();
        mint a[direct_limit], b[direct_limit + 1], neg[direct_limit + 1];
        copy(p.begin(), p.end(), a);
        copy(q.begin(), q.end(), b);
        for (; n; n >>= 1) {
            for (int i = 0; i <= k; ++i) neg[i] = i & 1 ? -b[i] : b[i];
            mint x[direct_limit], y[direct_limit + 1];
            auto at = [&](const mint *f, int last, int i) {
                Wide sum = 0;
                for (int j = max(0, i - k); j <= min(last, i); ++j)
                    sum += Wide(f[j].val) * neg[i - j].val;
                return mint::raw(sum % ntt_mod);
            };
            for (int i = 0; i < k; ++i) x[i] = at(a, k - 1, 2 * i + (n & 1));
            for (int i = 0; i <= k; ++i) y[i] = at(b, k, 2 * i);
            copy_n(x, k, a);
            copy_n(y, k + 1, b);
        }
        return a[0];
    }

    mint term(ll n) const {
        if (twist.empty()) return small_term(n);
        int m = twist.size();
        vector<mint> x = p, y, work(m);
        auto extend = [&](vector<mint>& f, mint high) {
            copy_n(f.begin(), m, work.begin());
            ntt.transform(work, 1);
            for (int i = 0; i < m; ++i) work[i] *= twist[i];
            work[0] -= high + high;
            ntt.transform(work, 0);
            copy(work.begin(), work.end(), f.begin() + m);
        };
        const auto *den = &q;
        size_t keep = queried ? cache_bytes / sizeof(mint) / q.size() : 0;
        queried = true;
        mint scale = m, high = lead;
        for (size_t j = 0; ; ++j) {
            const auto &g = *den;
            for (int i = 0; i < m; ++i) {
                Wide u = Wide(x[2 * i].val) * g[2 * i + 1].val;
                Wide v = Wide(x[2 * i + 1].val) * g[2 * i].val;
                if (n & 1) x[i] = mint::raw((u + Wide(ntt_mod) * ntt_mod - v) % ntt_mod) * reciprocal[i];
                else x[i] = mint::raw((u + v) % ntt_mod);
            }
            scale += scale;
            n >>= 1;
            if (!n) return accumulate(x.begin(), x.begin() + m, mint(0)) / scale;
            extend(x, 0);
            high *= high;
            if (j < powers.size()) {
                den = &powers[j];
                continue;
            }
            y.resize(2 * m);
            for (int i = 0; i < m; ++i) y[i] = g[2 * i] * g[2 * i + 1];
            extend(y, high);
            if (j < keep) {
                powers.emplace_back(std::move(y));
                den = &powers.back();
            } else den = &y;
        }
    }

    template<int V>
    friend mint count_words(const DFA<V>&, ll);

public:
    explicit DFAWordCounter(const DFA<W>& a) : DFAWordCounter(a, numeric_limits<ll>::max()) {}

    mint count(ll n) const {
        assert(n >= 0);
        if (n < (ll)seq.size()) return seq[n];
        if (ratio.val) {
            ll d = seq.size() - offset;
            return seq[offset + (n - offset) % d] * ratio.pow((n - offset) / d);
        }
        return q.empty() ? mint(0) : term(n);
    }
};

template<int W>
inline mint count_words(const DFA<W>& a, ll n) {
    assert(n >= 0);
    if (a.initial == -1) return mint(0);
    assert(a.next.size() == a.accept.size());
    assert(unsigned(a.initial) < a.accept.size());
    if (n == 0) return mint(bool(a.accept[a.initial]));
    if (a.next.size() == 1) {
        for ([[maybe_unused]] int to : a.next[0]) assert(to == -1 || to == 0);
        if (!a.accept[0]) return mint(0);
        return mint(int(W - count(a.next[0].begin(), a.next[0].end(), -1))).pow(n);
    }
    return DFAWordCounter<W>(a, n).count(n);
}

#endif

/**
 * @brief 有限状態DPの長さNの文字列数
 */
