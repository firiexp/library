#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SWAG_DEQUE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_STATIC_RANGE_SWAG_DEQUE_CPP

template<class G>
class TwoStackDeque {
    using T = typename G::T;
    struct Stack {
        vector<T> val, prod;
        size_t size() const { return val.size(); }
        bool empty() const { return val.empty(); }
        typename vector<T>::const_reference product() const { return prod.back(); }
        void pop_back() {
            val.pop_back();
            prod.pop_back();
        }
    };
    Stack left, right;

    template<bool Front>
    static T extend(const T& product, const T& value) {
        if constexpr (Front) return G::f(value, product);
        else return G::f(product, value);
    }

    template<bool Front>
    static void push(Stack& a, const T& x) {
        if (a.empty()) a.prod.push_back(x);
        else a.prod.push_back(extend<Front>(a.product(), x));
        a.val.push_back(x);
    }

    template<bool Front>
    static void redistribute(Stack& a, Stack& b) {
        if (b.empty()) return;
        size_t n = b.size(), mid = (n - 1) / 2;
        a.val.reserve(mid);
        a.prod.reserve(mid);
        for (size_t i = mid; i; --i) push<Front>(a, b.val[i]);
        for (size_t i = mid + 1, j = 0; i < n; ++i, ++j) {
            b.val[j] = std::move(b.val[i]);
            if (j) b.prod[j] = extend<!Front>(b.prod[j - 1], b.val[j]);
            else b.prod[j] = b.val[j];
        }
        b.val.erase(b.val.begin() + n / 2, b.val.end());
        b.prod.erase(b.prod.begin() + n / 2, b.prod.end());
    }

public:
    size_t size() const { return left.size() + right.size(); }
    bool empty() const { return left.empty() && right.empty(); }
    void push_front(const T& v) { push<true>(left, v); }
    void push_back(const T& v) { push<false>(right, v); }
    void pop_front() {
        if (left.empty()) redistribute<true>(left, right);
        else left.pop_back();
    }
    void pop_back() {
        if (right.empty()) redistribute<false>(right, left);
        else right.pop_back();
    }

    T fold() const {
        if (left.empty()) return right.empty() ? G::e() : right.product();
        if (right.empty()) return left.product();
        return G::f(left.product(), right.product());
    }
};

#endif

/**
 * @brief SWAG Deque
 */
