#ifndef FIRIEXP_LIBRARY_FPS_CORE_PRODUCT_POLYNOMIALS_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_PRODUCT_POLYNOMIALS_CPP

#include "../internal/poly.cpp"

inline poly product_polynomials(vector<poly> factors, int degree_limit = -1) {
    assert(degree_limit >= -1);
    if (degree_limit == 0) return poly();
    mint constant_product = 1;
    long long degree = 0;
    int shift = 0;
    vector<int> order;
    order.reserve(factors.size());
    for (int i = 0; i < (int)factors.size(); ++i) {
        auto& factor = factors[i];
        if (degree_limit != -1 && factor.size() > degree_limit) factor.v.resize(degree_limit);
        factor.shrink();
        if (factor.size() == 0) return poly();
        degree += factor.size() - 1;
        if (degree_limit == -1) assert(degree < (1 << 23));
        int first = 0;
        while (factor[first] == mint(0)) ++first;
        if (degree_limit != -1 && first >= degree_limit - shift) return poly();
        shift += first;
        if (first + 1 == factor.size()) {
            constant_product *= factor[first];
            vector<mint>().swap(factor.v);
        } else {
            if (first) factor.v.erase(factor.v.begin(), factor.v.begin() + first);
            order.push_back(i);
        }
    }
    int remaining = degree_limit == -1 ? -1 : degree_limit - shift;
    if (remaining != -1) {
        for (int i : order) {
            if (factors[i].size() > remaining) factors[i].v.resize(remaining);
            factors[i].shrink();
        }
    }
    if (order.empty()) {
        poly result(shift + 1);
        result[shift] = constant_product;
        return result;
    }
    auto less_size = [&](int i, int j) { return factors[i].size() < factors[j].size(); };
    if (!is_sorted(order.begin(), order.end(), less_size)) sort(order.begin(), order.end(), less_size);
    size_t first = 0, head = 0, tail = 0;
    auto pop = [&]() {
        if (head == tail || (first < order.size() && less_size(order[first], order[head])))
            return order[first++];
        return order[head++];
    };
    while (tail + 1 < order.size()) {
        int i = pop(), j = pop();
        assert(1LL * factors[i].size() + factors[j].size() - 1 <= (1 << 23));
        factors[i] *= factors[j];
        if (remaining != -1 && factors[i].size() > remaining) factors[i].v.resize(remaining);
        vector<mint>().swap(factors[j].v);
        order[tail++] = i;
    }
    auto& result = factors[pop()];
    if (remaining != -1) result.shrink();
    if (constant_product != mint(1)) result *= constant_product;
    if (shift) result.v.insert(result.v.begin(), shift, mint(0));
    return move(result);
}

#endif

/**
 * @brief 多項式列の積
 */
