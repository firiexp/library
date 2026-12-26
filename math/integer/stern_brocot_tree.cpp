#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_STERN_BROCOT_TREE_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_STERN_BROCOT_TREE_CPP

namespace SternBrocotTree {

enum Direction {
    Left,
    Right
};

struct Move {
    Direction dir;
    ll steps;
};

struct Node {
    ll p, q, r, s;

    Node() : p(0), q(1), r(1), s(0) {}
    Node(ll p, ll q, ll r, ll s) : p(p), q(q), r(r), s(s) {}

    ll num() const {
        assert(r >= 0 && p <= numeric_limits<ll>::max() - r);
        return p + r;
    }

    ll den() const {
        assert(s >= 0 && q <= numeric_limits<ll>::max() - s);
        return q + s;
    }
};

namespace detail {
inline constexpr ll limit = numeric_limits<ll>::max();

inline bool valid(Move move) {
    return (move.dir == Left || move.dir == Right) && move.steps >= 0;
}

inline bool valid(const vector<Move> &path) {
    for (auto move : path) if (!valid(move)) return false;
    return true;
}

inline ll take(ll &a, ll b) {
    ll steps = (a - 1) / b;
    a = (a - 1) % b + 1;
    return steps;
}

inline Move next(ll &a, ll &b) {
    if (a < b) return {Left, take(b, a)};
    return {Right, take(a, b)};
}

inline vector<Move> encode(ll a, ll b) {
    vector<Move> path;
    bool right = a > b;
    if (right) swap(a, b);
    if (a == 1) return {{right ? Right : Left, b - 1}};
#if defined(__GNUC__) || defined(__clang__)
    int bits = numeric_limits<unsigned long long>::digits - __builtin_clzll(a);
    path.reserve((bits * 3 + 3) / 4);
#endif
    while (a != b) {
        path.push_back({right ? Right : Left, take(b, a)});
        swap(a, b);
        right = !right;
    }
    return path;
}
}

inline Node apply(Node node, Move move) {
    assert(detail::valid(move));
    assert(node.p >= 0 && node.q >= 0 && node.r >= 0 && node.s >= 0);
    assert(node.p <= detail::limit - node.r && node.q <= detail::limit - node.s);
    if (move.dir == Left) {
        assert(!node.p || move.steps <= (detail::limit - node.num()) / node.p);
        assert(!node.q || move.steps <= (detail::limit - node.den()) / node.q);
        node.r += node.p * move.steps;
        node.s += node.q * move.steps;
    } else {
        assert(!node.r || move.steps <= (detail::limit - node.num()) / node.r);
        assert(!node.s || move.steps <= (detail::limit - node.den()) / node.s);
        node.p += node.r * move.steps;
        node.q += node.s * move.steps;
    }
    return node;
}

inline Node decode_path(const vector<Move> &path) {
    Node node;
    for (auto move : path) node = apply(node, move);
    return node;
}

inline vector<Move> encode_path(ll a, ll b) {
    assert(a > 0 && b > 0);
    if (a == b) return {};
    return detail::encode(a, b);
}

inline ll depth(const vector<Move> &path) {
    ll ret = 0;
    for (auto move : path) {
        assert((detail::valid(move) && move.steps <= detail::limit - ret)
            || (path.size() == 1 && move.dir == Left && move.steps == -1));
        ret += move.steps;
    }
    return ret;
}

inline vector<Move> lca_path(const vector<Move> &a, const vector<Move> &b) {
    assert(detail::valid(a) && detail::valid(b));
    vector<Move> ret;
    size_t i = 0, j = 0;
    ll sa = 0, sb = 0;
    while (i < a.size() && j < b.size()) {
        if (!sa) sa = a[i].steps;
        if (!sb) sb = b[j].steps;
        if (sa && sb) {
            if (a[i].dir != b[j].dir) break;
            if (ret.empty()) ret.reserve(min(size_t(8), min(a.size(), b.size())));
            ll steps = min(sa, sb);
            ret.push_back({a[i].dir, steps});
            sa -= steps;
            sb -= steps;
        }
        if (!sa) ++i;
        if (!sb) ++j;
    }
    return ret;
}

inline vector<Move> ancestor_path(const vector<Move> &path, ll k) {
    assert(detail::valid(path));
    if (k < 0) return {{Left, -1}};
    vector<Move> ret;
    ret.reserve(min(path.size(), size_t(k)));
    for (auto move : path) {
        if (!k) break;
        if (!move.steps) continue;
        ll steps = min(move.steps, k);
        ret.push_back({move.dir, steps});
        k -= steps;
    }
    if (k) return {{Left, -1}};
    return ret;
}

inline Node ancestor(ll a, ll b, ll k) {
    assert(a > 0 && b > 0);
    if (k < 0 || k >= max(a, b)) return Node(-1, -1, 0, 0);
    Node node;
    while (k && a != b) {
        auto move = detail::next(a, b);
        move.steps = min(move.steps, k);
        node = apply(node, move);
        k -= move.steps;
    }
    return k ? Node(-1, -1, 0, 0) : node;
}

inline Node range(ll a, ll b) {
    assert(a > 0 && b > 0);
    Node node;
    if (a < b) node = apply(node, {Left, detail::take(b, a)});
    while (a != b) {
        ll diff = a - b;
        if (diff >= b || b - diff > diff) break;
        a = diff;
        b -= diff;
        node = apply(apply(node, {Right, 1}), {Left, 1});
    }
    while (a != b) {
        node = apply(node, {Right, detail::take(a, b)});
        if (a == b) break;
        node = apply(node, {Left, detail::take(b, a)});
    }
    return node;
}

inline Node lca(ll a, ll b, ll c, ll d) {
    assert(a > 0 && b > 0 && c > 0 && d > 0);
    if (a == c && b == d) return range(a, b);
    Node node;
    while (a != b && c != d && (a < b) == (c < d)) {
        auto u = detail::next(a, b), v = detail::next(c, d);
        node = apply(node, {u.dir, min(u.steps, v.steps)});
        if (u.steps != v.steps) break;
    }
    return node;
}

template<class Pred>
inline pair<pair<ll, ll>, pair<ll, ll>> binary_search(ll max_num, ll max_den, Pred pred) {
    assert(max_num >= 0 && max_den >= 0);
    if (!max_num || !max_den) return {{0, 1}, {1, 0}};
    bool update_left = pred(1LL, 1LL);
    ll x = !update_left, y = update_left, p = y, q = x;
    while (true) {
        x += p;
        y += q;
        if (p > max_num - x || q > max_den - y) break;
        if (bool(pred(x + p, y + q)) == update_left) {
            ll limit;
            if (max_num == max_den) limit = (max_num - max(x, y)) / max(p, q);
            else {
                limit = p ? (max_num - x) / p : max_den;
                if (q) limit = min(limit, (max_den - y) / q);
            }
            auto same = [&](ll k) { return bool(pred(x + k * p, y + k * q)) == update_left; };
            if (limit == 1 || same(limit)) {
                x += p * limit;
                y += q * limit;
                break;
            }
            --limit;
            ll steps = 1;
            while (steps <= limit / 2 && same(2 * steps)) steps *= 2;
            for (ll bit = steps / 2; bit > 0; bit /= 2) {
                if (bit <= limit - steps && same(steps + bit)) steps += bit;
            }
            x += p * steps;
            y += q * steps;
        }
        swap(p, x);
        swap(q, y);
        update_left = !update_left;
    }
    if (update_left) return {{x, y}, {p, q}};
    return {{p, q}, {x, y}};
}

}

#endif

/**
 * @brief Stern-Brocot木
 */
