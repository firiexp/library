#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SWAG_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SWAG_CPP

template<class G>
class SWAG {
    using T = typename G::T;
    static constexpr bool inplace = is_trivially_destructible_v<T> && is_assignable_v<T&, T>;
    static constexpr bool memoize = inplace && !is_scalar_v<T>;
    vector<T> in, outsum;
    optional<T> in_total;
    size_t head = 0;
    bool cached = false;

public:
    size_t size() const { return in.size() + (head < outsum.size() ? outsum.size() - head : 0); }
    bool empty() const { return in.empty() && head >= outsum.size(); }

    void push(const T& v) {
        if constexpr (is_scalar_v<T>) in_total.emplace(G::f(in.empty() ? G::e() : *in_total, v));
        else if (in.empty()) in_total.emplace(v);
        else {
            T next = G::f(*in_total, v);
            in_total.emplace(std::move_if_noexcept(next));
        }
        in.push_back(v);
        if constexpr (memoize) cached = false;
    }

    void pop() {
        assert(!empty());
        if constexpr (memoize) cached = false;
        if constexpr (inplace) {
            if (head < outsum.size()) {
                ++head;
                return;
            }
            outsum.clear();
            outsum.swap(in);
            head = 1;
            for (size_t i = outsum.size() - 1; i > 1; --i)
                outsum[i - 1] = G::f(outsum[i - 1], outsum[i]);
        } else {
            if (!outsum.empty()) {
                outsum.pop_back();
                return;
            }
            if (in.size() > 1) {
                outsum.reserve(in.size() - 1);
                outsum.push_back(in.back());
                for (size_t i = in.size() - 2; i > 0; --i) {
                    T next = G::f(in[i], outsum.back());
                    outsum.push_back(std::move_if_noexcept(next));
                }
            }
            in.clear();
        }
        in_total.reset();
    }

    T fold() {
        if constexpr (is_scalar_v<T>)
            return G::f(head < outsum.size() ? outsum[head] : G::e(), in.empty() ? G::e() : *in_total);
        if (head >= outsum.size()) return in.empty() ? G::e() : *in_total;
        const T& left = inplace ? outsum[head] : outsum.back();
        if (in.empty()) return left;
        if constexpr (memoize) {
            if (!cached) {
                outsum[0] = G::f(left, *in_total);
                cached = true;
            }
            return outsum[0];
        } else return G::f(left, *in_total);
    }
};

#endif

/**
 * @brief SWAG
 */
