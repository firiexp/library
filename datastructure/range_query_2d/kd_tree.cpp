#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_KD_TREE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_RANGE_QUERY_2D_KD_TREE_CPP

#include "../../util/internal/simd.cpp"
#if FIRIEXP_HAS_X86_SIMD
#include <immintrin.h>
#endif

template<class T>
class KDTree {
public:
    using Coord = long long;
#if defined(__SIZEOF_INT128__)
    using Distance = __int128_t;
#else
    using Distance = long long;
#endif

    struct Point {
        Coord x, y;
        T w;
    };

    explicit KDTree(const std::vector<Point>& input) : ids(input.size()) {
        assert(input.size() <= std::numeric_limits<int>::max());
        int n = input.size();
        if (n == 0) return;
        int count = (n - 1) / bucket + 1;
        {
            std::vector<Site> sites;
            sites.reserve(n);
            Bounds box{input[0].x, input[0].y, input[0].x, input[0].y};
            for (int i = 0; i < n; ++i) {
                const auto& p = input[i];
                sites.push_back({p.x, p.y, i});
                box.include(p.x, p.y);
            }
            nodes.reserve(2 * count - 1);
            build(input, sites.data(), 0, n, box, 0, false);
        }
        weights.resize(count);
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (grouped) {
            if (FIRIEXP_SIMD_HAS_AVX512F()) {
                const auto& a = nodes[0];
                constexpr U limit = std::numeric_limits<unsigned>::max();
                if (gap(a.xmin, a.xmax) < limit && gap(a.ymin, a.ymax) < limit) {
                    store(input, offset_x, offset_y);
                    pack(compact_groups, 0);
                    return;
                }
                pack(groups, 0);
            }
        }
#endif
        store(input, xs, ys);
    }

    int nearest(Coord x, Coord y) const {
        int best = -1;
        if (nodes.empty()) return best;
        const auto& n = nodes[0];
        if ((gap(x, n.xmin) | gap(x, n.xmax) | gap(y, n.ymin) | gap(y, n.ymax)) >> 31) {
            SquaredDistance distance{};
            nearest(0, x, y, best, distance);
        } else {
            U distance = std::numeric_limits<Coord>::max();
            nearest(0, x, y, best, distance);
        }
        return best;
    }

    template<class F>
    void enumerate_within(Coord x, Coord y, Distance radius_squared, F&& f) const {
        if (radius_squared < 0) return;
        enumerate(Circle{x, y, radius_squared}, f);
    }

    template<class F>
    void enumerate_rectangle(Coord l, Coord d, Coord r, Coord u, F&& f) const {
        if (l >= r || d >= u) return;
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (grouped) {
            if (!offset_x.empty()) {
                query_simd(l, d, r, u, compact_groups, offset_x, offset_y, f);
                return;
            }
            if (!groups.empty()) {
                query_simd(l, d, r, u, groups, xs, ys, f);
                return;
            }
        }
#endif
        enumerate(Rectangle{l, d, r, u}, f);
    }

    T sum(Coord l, Coord d, Coord r, Coord u) const {
        if (l >= r || d >= u) return T{};
#if FIRIEXP_HAS_X86_SIMD
        if constexpr (grouped) {
            if (!offset_x.empty()) return query_simd(l, d, r, u, compact_groups, offset_x, offset_y);
            if (!groups.empty()) return query_simd(l, d, r, u, groups, xs, ys);
        }
#endif
        Total result{};
        Rectangle rect{l, d, r, u};
        visit(rect, [&](const Node& node) { result += node.total; }, [&](const Node& node) {
            int k = node.first / bucket;
            const auto* data = weights[k].a;
            if constexpr (integral) {
                bool x = l <= node.xmin && node.xmax < r;
                bool y = d <= node.ymin && node.ymax < u;
                U sum = 0;
                if (x || y) {
                    const auto* axis = x ? ys[k].a : xs[k].a;
                    U start = x ? d : l, width = U(x ? u : r) - start;
                    for (int i = 0; i < bucket; ++i) sum += U(data[i]) * (U(axis[i]) - start < width);
                } else {
                    for (int i = 0; i < bucket; ++i) {
                        bool hit = rect.contains(xs[k].a[i], ys[k].a[i]);
                        sum += U(data[i]) * hit;
                    }
                }
                result += sum;
            } else {
                for (int i = 0; i < node.last - node.first; ++i)
                    if (rect.contains(xs[k].a[i], ys[k].a[i])) result += data[i];
            }
        });
        return weight(result);
    }

private:
    using U = unsigned long long;
    static constexpr bool grouped = std::is_integral_v<T> && sizeof(T) == 8;
    static constexpr bool integral = std::is_integral_v<T> && sizeof(T) <= sizeof(U);
    static_assert(std::numeric_limits<U>::digits == 64);
    static constexpr int bucket = 32;
#if defined(__SIZEOF_INT128__)
    using Wide = __uint128_t;
    using Weight = std::conditional_t<std::is_same_v<T, __int128_t>, Wide, T>;
#else
    using Wide = std::pair<U, U>;
    using Weight = T;
#endif
    using Total = std::conditional_t<integral, U, Weight>;
    using SquaredDistance = std::pair<bool, Wide>;

    static T weight(const Total& value) {
        if constexpr (!std::is_same_v<T, Total> && std::numeric_limits<T>::is_signed &&
                      std::numeric_limits<T>::is_bounded) {
            if (value > Total(std::numeric_limits<T>::max())) return T(-1 - T(~value));
        }
        return value;
    }

    struct Bounds {
        Coord xmin, ymin, xmax, ymax;

        void include(Coord x, Coord y) {
            xmin = std::min(xmin, x);
            xmax = std::max(xmax, x);
            ymin = std::min(ymin, y);
            ymax = std::max(ymax, y);
        }
    };

    struct Node : Bounds {
        Total total;
        int first, last, past, right = -1;

        bool leaf() const { return right == -1; }
    };

    template<class V>
    struct Block {
        alignas(64) alignas(V) V a[bucket]{};
    };

    std::vector<int> ids;
    std::vector<Block<Coord>> xs, ys;
    std::vector<Block<T>> weights;
    std::vector<Node> nodes;

    template<class V>
    void store(const std::vector<Point>& input, std::vector<Block<V>>& ax, std::vector<Block<V>>& ay) {
        ax.resize(weights.size());
        ay.resize(weights.size());
        for (int i = 0; i < int(ids.size()); ++i) {
            const auto& p = input[ids[i]];
            int k = i / bucket, j = i % bucket;
            if constexpr (sizeof(V) == 4) {
                ax[k].a[j] = p.x - nodes[0].xmin;
                ay[k].a[j] = p.y - nodes[0].ymin;
            } else {
                ax[k].a[j] = p.x;
                ay[k].a[j] = p.y;
            }
            weights[k].a[j] = p.w;
        }
    }

    std::pair<Coord, Coord> point(int k, int j) const {
#if FIRIEXP_HAS_X86_SIMD
        if (!offset_x.empty()) return {nodes[0].xmin + offset_x[k].a[j], nodes[0].ymin + offset_y[k].a[j]};
#endif
        return {xs[k].a[j], ys[k].a[j]};
    }

#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
    template<class V>
    struct alignas(64) Group {
        static constexpr int lanes = 64 / sizeof(V);
        static constexpr int depth = lanes == 16 ? 4 : 3;
        V xmin[lanes], ymin[lanes], xmax[lanes], ymax[lanes];
        U total[lanes];
        int child[lanes], end[lanes];
    };

    std::vector<Group<Coord>> groups;
    std::vector<Group<unsigned>> compact_groups;
    std::vector<Block<unsigned>> offset_x, offset_y;

    template<class V>
    int pack(std::vector<Group<V>>& rows, int i) {
        int q = rows.size();
        rows.emplace_back();
        int k = 0;
        fill_group(rows, q, i, 0, k);
        return q;
    }

    template<class V>
    void fill_group(std::vector<Group<V>>& rows, int q, int i, int level, int& next) {
        const auto& node = nodes[i];
        bool leaf = node.leaf() || node.last - node.first <= 2 * bucket;
        if (level != Group<V>::depth && !leaf) {
            fill_group(rows, q, i + 1, level + 1, next);
            fill_group(rows, q, node.right, level + 1, next);
            return;
        }
        int sub = leaf ? node.first / bucket : ~pack(rows, i);
        auto& g = rows[q];
        assert(next < Group<V>::lanes);
        int k = next++;
        Coord x = sizeof(V) == 4 ? nodes[0].xmin : 0;
        Coord y = sizeof(V) == 4 ? nodes[0].ymin : 0;
        g.xmin[k] = node.xmin - x;
        g.xmax[k] = node.xmax - x;
        g.ymin[k] = node.ymin - y;
        g.ymax[k] = node.ymax - y;
        g.total[k] = node.total;
        g.child[k] = sub;
        g.end[k] = (node.last - 1) / bucket + 1;
    }

    template<class V>
    __attribute__((target("avx512f")))
    static __m512i load(const V* v) {
        if constexpr (sizeof(V) == 4)
            return _mm512_maskz_cvtepu32_epi64(255, _mm256_load_si256((const __m256i*)v));
        else return _mm512_load_si512(v);
    }

    template<class V>
    __attribute__((target("avx512f")))
    void nearest_block(Coord x, Coord y, int k, int& best, U& distance, const V* ax, const V* ay) const {
        auto px = _mm512_set1_epi64(x), py = _mm512_set1_epi64(y);
        auto bound = _mm512_set1_epi64(distance);
        auto low = bound;
        auto index = _mm512_setzero_si512();
        for (int j = 0; j < bucket; j += 8) {
            auto dx = _mm512_sub_epi64(px, load(ax + j));
            auto dy = _mm512_sub_epi64(py, load(ay + j));
            auto v = _mm512_add_epi64(_mm512_maskz_mul_epi32(255, dx, dx), _mm512_maskz_mul_epi32(255, dy, dy));
            auto mask = _mm512_cmplt_epu64_mask(v, low);
            index = _mm512_mask_mov_epi64(index, mask, _mm512_set1_epi64(j));
            low = _mm512_mask_mov_epi64(low, mask, v);
        }
        if (_mm512_cmplt_epu64_mask(low, bound)) {
            alignas(64) U buf[8], offset[8];
            _mm512_store_si512(buf, low);
            _mm512_store_si512(offset, index);
            for (int j = 0; j < 8; ++j) {
                if (buf[j] < distance) {
                    best = ids[k * bucket + offset[j] + j];
                    distance = buf[j];
                }
            }
        }
    }

    template<class V>
    __attribute__((target("avx512f")))
    static __mmask16 inside_mask(const V* data, __m512i base, __m512i len) {
        auto x = _mm512_load_si512(data);
        if constexpr (sizeof(V) == 4) return _mm512_cmplt_epu32_mask(_mm512_sub_epi32(x, base), len);
        else return _mm512_cmplt_epu64_mask(_mm512_sub_epi64(x, base), len);
    }

    template<class V>
    __attribute__((target("avx512f")))
    static int below(__m512i a, __m512i b) {
        if constexpr (sizeof(V) == 4) return _mm512_cmplt_epu32_mask(a, b);
        else return _mm512_cmplt_epi64_mask(a, b);
    }

    template<int lanes, class P>
    __attribute__((target("avx512f")))
    static __m512i add(__m512i acc, __mmask16 m, const P* data) {
        acc = _mm512_mask_add_epi64(acc, m, acc, _mm512_load_si512(data));
        if constexpr (lanes == 16)
            acc = _mm512_mask_add_epi64(acc, m >> 8, acc, _mm512_load_si512(data + 8));
        return acc;
    }

    template<class V, class F = std::nullptr_t>
    __attribute__((target("avx512f")))
    T query_simd(Coord l, Coord d, Coord r, Coord u, const std::vector<Group<V>>& rows,
                 const std::vector<Block<V>>& ax, const std::vector<Block<V>>& ay, F&& f = nullptr) const {
        constexpr int lanes = Group<V>::lanes;
        constexpr bool aggregate = std::is_same_v<F, std::nullptr_t>;
        __m512i total = _mm512_setzero_si512();
        __m512i left = _mm512_set1_epi64(l), bottom = _mm512_set1_epi64(d);
        __m512i w = _mm512_set1_epi64(U(r) - l), h = _mm512_set1_epi64(U(u) - d);
        __m512i right = _mm512_set1_epi64(r), top = _mm512_set1_epi64(u);
        if constexpr (lanes == 16) {
            const auto& n = nodes[0];
            auto offset = [](Coord v, Coord low, Coord high) -> unsigned {
                if (v <= low) return 0;
                return v <= high ? U(v) - low : U(high) - low + 1;
            };
            unsigned x = offset(l, n.xmin, n.xmax), y = offset(d, n.ymin, n.ymax);
            left = _mm512_set1_epi32(x);
            bottom = _mm512_set1_epi32(y);
            right = _mm512_set1_epi32(offset(r, n.xmin, n.xmax));
            top = _mm512_set1_epi32(offset(u, n.ymin, n.ymax));
            w = _mm512_sub_epi32(right, left);
            h = _mm512_sub_epi32(top, bottom);
        }
        constexpr int capacity = 1 + (lanes - 1) * (std::numeric_limits<int>::digits / Group<V>::depth);
        int stack[capacity], size = 1;
        stack[0] = 0;
        while (size) {
            const auto& g = rows[stack[--size]];
            auto x0 = _mm512_load_si512(g.xmin), y0 = _mm512_load_si512(g.ymin);
            auto x1 = _mm512_load_si512(g.xmax), y1 = _mm512_load_si512(g.ymax);
            int hit = below<V>(x0, right) & ~below<V>(x1, left) & below<V>(y0, top) & ~below<V>(y1, bottom);
            int all_x = below<V>(x1, right) & ~below<V>(x0, left);
            int all_y = below<V>(y1, top) & ~below<V>(y0, bottom);
            int partial = hit;
            if constexpr (aggregate) {
                total = add<lanes>(total, all_x & all_y, g.total);
                partial &= ~(all_x & all_y);
            }
            while (partial) {
                int k = __builtin_ctz(partial);
                partial &= partial - 1;
                int child = g.child[k];
                if (child < 0) {
                    assert(size < capacity);
                    stack[size++] = ~child;
                    continue;
                }
                bool x = all_x >> k & 1, y = all_y >> k & 1;
                if constexpr (!aggregate) {
                    if (x && y) {
                        int end = std::min(ids.size(), std::size_t(g.end[k]) * bucket);
                        for (int i = child * bucket; i < end; ++i) f(ids[i]);
                        continue;
                    }
                }
                for (int id = child; id < g.end[k]; ++id) {
                    [[maybe_unused]] unsigned selected = 0;
                    [[maybe_unused]] const T* data = weights[id].a;
                    if (x || y) {
                        const auto* a = x ? ay[id].a : ax[id].a;
                        auto base = x ? bottom : left, len = x ? h : w;
                        for (int j = 0; j < bucket; j += lanes) {
                            auto inside = inside_mask(a + j, base, len);
                            if constexpr (aggregate) total = add<lanes>(total, inside, data + j);
                            else selected |= unsigned(inside) << j;
                        }
                    } else {
                        for (int j = 0; j < bucket; j += lanes) {
                            auto inside = inside_mask(ax[id].a + j, left, w) &
                                          inside_mask(ay[id].a + j, bottom, h);
                            if constexpr (aggregate) total = add<lanes>(total, inside, data + j);
                            else selected |= unsigned(inside) << j;
                        }
                    }
                    if constexpr (!aggregate) {
                        while (selected) {
                            int i = id * bucket + __builtin_ctz(selected);
                            if (i < int(ids.size())) f(ids[i]);
                            selected &= selected - 1;
                        }
                    }
                }
            }
        }
        if constexpr (!aggregate) return T{};
        alignas(64) U buf[8];
        _mm512_store_si512(buf, total);
        U result = 0;
        for (U v : buf) result += v;
        return weight(result);
    }
#endif

    struct Site {
        Coord x, y;
        int id;
    };

    int build(const std::vector<Point>& input, Site* sites, int l, int r, Bounds box, int depth, bool prev_y) {
        int blocks = (r - l - 1) / bucket + 1;
        int i = nodes.size();
        nodes.emplace_back();
        auto& node = nodes[i];
        node.first = l;
        node.last = r;
        if (blocks == 1 || (box.xmin == box.xmax && box.ymin == box.ymax)) {
            node.xmin = node.xmax = sites[l].x;
            node.ymin = node.ymax = sites[l].y;
            node.total = Total{};
            for (int j = l; j < r; ++j) {
                node.include(sites[j].x, sites[j].y);
                ids[j] = sites[j].id;
                node.total += input[ids[j]].w;
            }
        } else {
            int m = l + (blocks / 2) * bucket;
            auto [xmin, ymin, xmax, ymax] = box;
            bool by_y = depth % 2 == 0 ? gap(xmin, xmax) < gap(ymin, ymax) / 2 : !prev_y;
            if (xmin == xmax || ymin == ymax) by_y = xmin == xmax;
            if (by_y) {
                std::nth_element(sites + l, sites + m, sites + r, [](const Site& a, const Site& b) {
                    return std::tie(a.y, a.x) < std::tie(b.y, b.x);
                });
            } else {
                std::nth_element(sites + l, sites + m, sites + r, [](const Site& a, const Site& b) {
                    return std::tie(a.x, a.y) < std::tie(b.x, b.y);
                });
            }
            Bounds lo = box, hi = box;
            if (by_y) lo.ymax = hi.ymin = sites[m].y;
            else lo.xmax = hi.xmin = sites[m].x;
            int left = build(input, sites, l, m, lo, depth + 1, by_y);
            node.right = build(input, sites, m, r, hi, depth + 1, by_y);
            const auto& a = nodes[left];
            const auto& b = nodes[node.right];
            node.xmin = std::min(a.xmin, b.xmin);
            node.ymin = std::min(a.ymin, b.ymin);
            node.xmax = std::max(a.xmax, b.xmax);
            node.ymax = std::max(a.ymax, b.ymax);
            node.total = a.total;
            node.total += b.total;
        }
        node.past = nodes.size();
        return i;
    }

    static U gap(Coord a, Coord b) {
        return a < b ? U(b) - U(a) : U(a) - U(b);
    }

    static SquaredDistance norm(U x, U y) {
#if defined(__SIZEOF_INT128__)
        Wide xx = Wide(x) * x, sum = xx + Wide(y) * y;
        return {sum < xx, sum};
#else
        auto high = [](U d) {
            U a = d >> 32, b = d & 0xffffffff;
            return a * a + ((a * b) >> 31) + (d * d < b * b);
        };
        U lo = x * x + y * y, a = high(x), hi = a + high(y);
        bool carry = lo < x * x;
        return {hi < a || hi + carry < hi, {hi + carry, lo}};
#endif
    }

    template<class D>
    static D squared_distance(Coord x, Coord y, Coord px, Coord py) {
        if constexpr (std::is_same_v<D, U>) {
            U dx = U(x) - px, dy = U(y) - py;
            return dx * dx + dy * dy;
        } else {
            return norm(gap(x, px), gap(y, py));
        }
    }

    template<class D>
    static D lower_bound(const Node& node, Coord x, Coord y) {
        return squared_distance<D>(x, y, std::clamp(x, node.xmin, node.xmax),
                                   std::clamp(y, node.ymin, node.ymax));
    }

    template<class D>
    void nearest(int i, Coord x, Coord y, int& best, D& distance) const {
        const auto& node = nodes[i];
        if (node.leaf()) {
            bool same = node.xmin == node.xmax && node.ymin == node.ymax;
            int len = same ? 1 : node.last - node.first;
            int k = node.first / bucket;
#if FIRIEXP_HAS_X86_SIMD
            if constexpr (std::is_same_v<D, U>) {
                if (len == bucket && FIRIEXP_SIMD_HAS_AVX512F()) {
                    if (!offset_x.empty()) {
                        return nearest_block(x - nodes[0].xmin, y - nodes[0].ymin, k, best, distance,
                                             offset_x[k].a, offset_y[k].a);
                    }
                    return nearest_block(x, y, k, best, distance, xs[k].a, ys[k].a);
                }
            }
#endif
            for (int j = 0; j < len; ++j) {
                auto [px, py] = point(k, j);
                auto candidate = squared_distance<D>(x, y, px, py);
                if (best < 0 || candidate < distance) {
                    best = ids[node.first + j];
                    distance = candidate;
                }
            }
            return;
        }
        int a = i + 1, b = node.right;
        auto left = lower_bound<D>(nodes[a], x, y);
        auto right = lower_bound<D>(nodes[b], x, y);
        if (right < left) {
            std::swap(a, b);
            std::swap(left, right);
        }
        if (best < 0 || left < distance) nearest(a, x, y, best, distance);
        if (best < 0 || right < distance) nearest(b, x, y, best, distance);
    }

    struct Circle {
        Coord x, y;
        Distance radius;

        bool hit(U dx, U dy) const {
            auto value = norm(dx, dy);
#if defined(__SIZEOF_INT128__)
            return !value.first && value.second <= Wide(radius);
#else
            return !value.first && value.second.first == 0 && value.second.second <= U(radius);
#endif
        }

        bool disjoint(const Node& node) const {
            return !contains(std::clamp(x, node.xmin, node.xmax), std::clamp(y, node.ymin, node.ymax));
        }

        bool covers(const Node& node) const {
            return hit(std::max(gap(x, node.xmin), gap(x, node.xmax)),
                       std::max(gap(y, node.ymin), gap(y, node.ymax)));
        }

        bool contains(Coord px, Coord py) const { return hit(gap(x, px), gap(y, py)); }
    };

    struct Rectangle {
        Coord l, d, r, u;

        bool disjoint(const Node& node) const {
            return node.xmax < l || r <= node.xmin || node.ymax < d || u <= node.ymin;
        }

        bool covers(const Node& node) const {
            return l <= node.xmin && node.xmax < r && d <= node.ymin && node.ymax < u;
        }

        bool contains(Coord px, Coord py) const {
            return U(px) - U(l) < U(r) - U(l) && U(py) - U(d) < U(u) - U(d);
        }
    };

    template<class Region, class All, class Partial>
    void visit(const Region& area, All all, Partial partial) const {
        for (int i = 0; i < int(nodes.size());) {
            const auto& node = nodes[i];
            if (area.disjoint(node)) {
                i = node.past;
            } else if (area.covers(node)) {
                all(node);
                i = node.past;
            } else {
                if (node.leaf()) partial(node);
                ++i;
            }
        }
    }

    template<class Region, class F>
    void enumerate(const Region& area, F& f) const {
        visit(area, [&](const Node& node) {
            for (int i = node.first; i < node.last; ++i) f(ids[i]);
        }, [&](const Node& node) {
            int k = node.first / bucket;
            for (int i = 0; i < node.last - node.first; ++i) {
                auto [x, y] = point(k, i);
                if (area.contains(x, y)) f(ids[node.first + i]);
            }
        });
    }
};

#endif

/**
 * @brief 2次元 kd 木
 */
