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
            if (FIRIEXP_SIMD_HAS_AVX2()) {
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
        alignas(32) alignas(V) V a[bucket]{};
    };

    std::vector<int> ids;
    std::vector<Block<Coord>> xs, ys;
    std::vector<Block<T>> weights;
    std::vector<Node> nodes;

    static int encode32(unsigned u) {
        return int(u ^ 0x80000000U);
    }

    static U decode32(int v) {
        return unsigned(v) ^ 0x80000000U;
    }

    template<class V>
    void store(const std::vector<Point>& input, std::vector<Block<V>>& ax, std::vector<Block<V>>& ay) {
        ax.resize(weights.size());
        ay.resize(weights.size());
        for (int i = 0; i < int(ids.size()); ++i) {
            const auto& p = input[ids[i]];
            int k = i / bucket, j = i % bucket;
            if constexpr (sizeof(V) == 4) {
                ax[k].a[j] = encode32(unsigned(U(p.x) - U(nodes[0].xmin)));
                ay[k].a[j] = encode32(unsigned(U(p.y) - U(nodes[0].ymin)));
            } else {
                ax[k].a[j] = p.x;
                ay[k].a[j] = p.y;
            }
            weights[k].a[j] = p.w;
        }
    }

    std::pair<Coord, Coord> point(int k, int j) const {
#if FIRIEXP_HAS_X86_SIMD
        if (!offset_x.empty()) {
            return {Coord(U(nodes[0].xmin) + decode32(offset_x[k].a[j])),
                    Coord(U(nodes[0].ymin) + decode32(offset_y[k].a[j]))};
        }
#endif
        return {xs[k].a[j], ys[k].a[j]};
    }

#if FIRIEXP_HAS_X86_SIMD && (defined(__GNUC__) || defined(__clang__))
    template<class V>
    struct alignas(32) Group {
        static constexpr int lanes = 32 / sizeof(V);
        static constexpr int depth = lanes == 8 ? 3 : 2;
        V xmin[lanes], ymin[lanes], xmax[lanes], ymax[lanes];
        U total[lanes];
        int child[lanes], end[lanes];
    };

    std::vector<Group<Coord>> groups;
    std::vector<Group<int>> compact_groups;
    std::vector<Block<int>> offset_x, offset_y;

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
        if constexpr (sizeof(V) == 4) {
            U x = nodes[0].xmin, y = nodes[0].ymin;
            g.xmin[k] = encode32(unsigned(U(node.xmin) - x));
            g.xmax[k] = encode32(unsigned(U(node.xmax) - x));
            g.ymin[k] = encode32(unsigned(U(node.ymin) - y));
            g.ymax[k] = encode32(unsigned(U(node.ymax) - y));
        } else {
            g.xmin[k] = node.xmin;
            g.xmax[k] = node.xmax;
            g.ymin[k] = node.ymin;
            g.ymax[k] = node.ymax;
        }
        g.total[k] = node.total;
        g.child[k] = sub;
        g.end[k] = (node.last - 1) / bucket + 1;
    }

    template<class V>
    __attribute__((target("avx2")))
    static __m256i load4(const V* v) {
        if constexpr (sizeof(V) == 4) return _mm256_cvtepi32_epi64(_mm_load_si128((const __m128i*)v));
        else return _mm256_load_si256((const __m256i*)v);
    }

    template<class V>
    __attribute__((target("avx2")))
    void nearest_block(Coord x, Coord y, int k, int& best, U& distance, const V* ax, const V* ay) const {
        auto px = _mm256_set1_epi64x(x), py = _mm256_set1_epi64x(y);
        auto bound = _mm256_set1_epi64x(distance);
        auto low = bound;
        auto index = _mm256_setzero_si256();
        for (int j = 0; j < bucket; j += 4) {
            auto dx = _mm256_sub_epi64(px, load4(ax + j));
            auto dy = _mm256_sub_epi64(py, load4(ay + j));
            auto v = _mm256_add_epi64(_mm256_mul_epi32(dx, dx), _mm256_mul_epi32(dy, dy));
            auto mask = _mm256_cmpgt_epi64(low, v);
            index = _mm256_blendv_epi8(index, _mm256_set1_epi64x(j), mask);
            low = _mm256_blendv_epi8(low, v, mask);
        }
        if (_mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpgt_epi64(bound, low)))) {
            alignas(32) U buf[4], offset[4];
            _mm256_store_si256((__m256i*)buf, low);
            _mm256_store_si256((__m256i*)offset, index);
            for (int j = 0; j < 4; ++j) {
                if (buf[j] < distance) {
                    best = ids[k * bucket + offset[j] + j];
                    distance = buf[j];
                }
            }
        }
    }

    template<class V>
    __attribute__((target("avx2")))
    static __m256i below(__m256i a, __m256i b) {
        if constexpr (sizeof(V) == 4) return _mm256_cmpgt_epi32(b, a);
        else return _mm256_cmpgt_epi64(b, a);
    }

    template<class V>
    __attribute__((target("avx2")))
    static __m256i inside_vec(const V* data, __m256i lo, __m256i hi) {
        auto x = _mm256_load_si256((const __m256i*)data);
        return _mm256_andnot_si256(below<V>(x, lo), below<V>(x, hi));
    }

    template<class V>
    __attribute__((target("avx2")))
    static int movemask(__m256i m) {
        if constexpr (sizeof(V) == 4) return _mm256_movemask_ps(_mm256_castsi256_ps(m));
        else return _mm256_movemask_pd(_mm256_castsi256_pd(m));
    }

    template<int lanes, class P>
    __attribute__((target("avx2")))
    static __m256i add(__m256i acc, __m256i m, const P* data) {
        if constexpr (lanes == 8) {
            auto m0 = _mm256_cvtepi32_epi64(_mm256_castsi256_si128(m));
            auto m1 = _mm256_cvtepi32_epi64(_mm256_extracti128_si256(m, 1));
            acc = _mm256_add_epi64(acc, _mm256_and_si256(m0, _mm256_load_si256((const __m256i*)data)));
            acc = _mm256_add_epi64(acc, _mm256_and_si256(m1, _mm256_load_si256((const __m256i*)(data + 4))));
        } else {
            acc = _mm256_add_epi64(acc, _mm256_and_si256(m, _mm256_load_si256((const __m256i*)data)));
        }
        return acc;
    }

    template<class V, class F = std::nullptr_t>
    __attribute__((target("avx2")))
    T query_simd(Coord l, Coord d, Coord r, Coord u, const std::vector<Group<V>>& rows,
                 const std::vector<Block<V>>& ax, const std::vector<Block<V>>& ay, F&& f = nullptr) const {
        constexpr int lanes = Group<V>::lanes;
        constexpr bool aggregate = std::is_same_v<F, std::nullptr_t>;
        __m256i total = _mm256_setzero_si256();
        __m256i left = _mm256_set1_epi64x(l), bottom = _mm256_set1_epi64x(d);
        __m256i right = _mm256_set1_epi64x(r), top = _mm256_set1_epi64x(u);
        if constexpr (lanes == 8) {
            const auto& n = nodes[0];
            auto offset = [](Coord v, Coord low, Coord high) -> int {
                if (v <= low) return encode32(0);
                return encode32(unsigned(v <= high ? U(v) - U(low) : U(high) - U(low) + 1));
            };
            left = _mm256_set1_epi32(offset(l, n.xmin, n.xmax));
            bottom = _mm256_set1_epi32(offset(d, n.ymin, n.ymax));
            right = _mm256_set1_epi32(offset(r, n.xmin, n.xmax));
            top = _mm256_set1_epi32(offset(u, n.ymin, n.ymax));
        }
        constexpr int capacity = 1 + (lanes - 1) * (std::numeric_limits<int>::digits / Group<V>::depth + 1);
        int stack[capacity], size = 1;
        stack[0] = 0;
        while (size) {
            const auto& g = rows[stack[--size]];
            auto x0 = _mm256_load_si256((const __m256i*)g.xmin), y0 = _mm256_load_si256((const __m256i*)g.ymin);
            auto x1 = _mm256_load_si256((const __m256i*)g.xmax), y1 = _mm256_load_si256((const __m256i*)g.ymax);
            auto hit_x = _mm256_andnot_si256(below<V>(x1, left), below<V>(x0, right));
            auto hit_y = _mm256_andnot_si256(below<V>(y1, bottom), below<V>(y0, top));
            auto hit_v = _mm256_and_si256(hit_x, hit_y);
            auto all_x_v = _mm256_andnot_si256(below<V>(x0, left), below<V>(x1, right));
            auto all_y_v = _mm256_andnot_si256(below<V>(y0, bottom), below<V>(y1, top));
            auto all_v = _mm256_and_si256(all_x_v, all_y_v);
            int all_x = movemask<V>(all_x_v), all_y = movemask<V>(all_y_v);
            int partial;
            if constexpr (aggregate) {
                total = add<lanes>(total, all_v, g.total);
                partial = movemask<V>(_mm256_andnot_si256(all_v, hit_v));
            } else {
                partial = movemask<V>(hit_v);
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
                        auto lo = x ? bottom : left, hi = x ? top : right;
                        for (int j = 0; j < bucket; j += lanes) {
                            auto inside = inside_vec(a + j, lo, hi);
                            if constexpr (aggregate) total = add<lanes>(total, inside, data + j);
                            else selected |= unsigned(movemask<V>(inside)) << j;
                        }
                    } else {
                        for (int j = 0; j < bucket; j += lanes) {
                            auto inside = _mm256_and_si256(inside_vec(ax[id].a + j, left, right),
                                                           inside_vec(ay[id].a + j, bottom, top));
                            if constexpr (aggregate) total = add<lanes>(total, inside, data + j);
                            else selected |= unsigned(movemask<V>(inside)) << j;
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
        alignas(32) U buf[4];
        _mm256_store_si256((__m256i*)buf, total);
        return weight(buf[0] + buf[1] + buf[2] + buf[3]);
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
                if (len == bucket && FIRIEXP_SIMD_HAS_AVX2()) {
                    if (!offset_x.empty()) {
                        return nearest_block((x - nodes[0].xmin) - (1LL << 31),
                                             (y - nodes[0].ymin) - (1LL << 31), k, best, distance,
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
