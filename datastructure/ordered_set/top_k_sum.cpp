#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_TOP_K_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_TOP_K_SUM_CPP

#include "order_statistic_tree.cpp"

template<class T, class SumT = long long, bool Largest = true>
class TopKSum {
    using Compare = conditional_t<Largest, greater<T>, less<T>>;
    using Tree = OrderStatisticTree<T, Compare, SumT>;
    using Small = vector<T>;
    static constexpr int limit = is_arithmetic_v<T> ? 512 : 0;

    variant<Small, Tree> data_;
    static constexpr bool nothrow_swap = is_nothrow_swappable_v<decltype(data_)> &&
        is_nothrow_swappable_v<optional<T>> && is_nothrow_swappable_v<SumT>;
    optional<T> boundary_, saved_boundary_;
    SumT selected_sum_ = SumT(0), total_sum_ = SumT(0);
    int K_ = 0, saved_rank_ = -1;

    static void swap_keys(optional<T>& a, optional<T>& b) {
        if constexpr (is_swappable_v<optional<T>>) a.swap(b);
        else {
            auto key = a;
            a = b;
            b = key;
        }
    }

    static auto lower(Small& a, const T& x) {
        auto it = a.begin();
        size_t n = a.size();
        if (!n || !Compare{}(a.front(), x)) return it;
        if (Compare{}(a.back(), x)) return a.end();
        while (n > 16) {
            size_t half = n / 2;
            it += Compare{}(it[half - 1], x) * half;
            n -= half;
        }
        return find_if(it, it + n, [&](const T& y) { return !Compare{}(y, x); });
    }

    void refresh_boundary() {
        if (auto a = get_if<Small>(&data_)) boundary_.emplace((*a)[K_ - 1]);
        else {
            const T& key = get<Tree>(data_).find_by_order(K_ - 1);
            boundary_.emplace(key);
        }
    }

    void add(const T& x) {
        if (auto a = get_if<Small>(&data_)) {
            if constexpr (limit) {
                if (a->size() < limit) {
                    if (a->empty()) a->reserve(8);
                    auto pos = lower(*a, x);
                    a->insert(pos, x);
                    return;
                }
                auto keys = std::move(*a);
                data_.template emplace<Tree>(std::move(keys));
            } else data_.template emplace<Tree>();
        }
        get<Tree>(data_).insert(x);
    }

    bool remove(const T& x) {
        if (auto a = get_if<Small>(&data_)) {
            if constexpr (limit) {
                auto pos = lower(*a, x);
                if (pos == a->end() || Compare{}(x, *pos)) return false;
                a->erase(pos);
                return true;
            } else return false;
        }
        return get<Tree>(data_).erase_one(x);
    }

public:
    explicit TopKSum() = default;

    explicit TopKSum(int K) : K_(K) {
        assert(K >= 0);
    }

    TopKSum(const TopKSum&) = default;

    TopKSum(TopKSum&& other) noexcept(noexcept(TopKSum()) && nothrow_swap) {
        swap(*this, other);
    }

    friend void swap(TopKSum& a, TopKSum& b) noexcept(nothrow_swap) {
        using std::swap;
        swap(a.data_, b.data_);
        swap_keys(a.boundary_, b.boundary_);
        swap_keys(a.saved_boundary_, b.saved_boundary_);
        swap(a.selected_sum_, b.selected_sum_);
        swap(a.total_sum_, b.total_sum_);
        swap(a.K_, b.K_);
        swap(a.saved_rank_, b.saved_rank_);
    }

    TopKSum& operator=(TopKSum other) noexcept(nothrow_swap) {
        swap(*this, other);
        return *this;
    }

    int k() const { return K_; }

    int size() const {
        auto a = get_if<Small>(&data_);
        return a ? int(a->size()) : get<Tree>(data_).size();
    }

    bool empty() const { return size() == 0; }
    bool has_kth() const { return K_ > 0 && K_ <= size(); }
    SumT total_sum() const { return total_sum_; }
    SumT sum_topk() const { return selected_sum_; }

    T kth() const {
        assert(has_kth());
        return *boundary_;
    }

    void set_k(int new_k) {
        assert(new_k >= 0);
        if (new_k == K_) return;
        int previous = K_;
        K_ = new_k;
        if (!has_kth()) {
            selected_sum_ = K_ ? total_sum_ : SumT(0);
            boundary_.reset();
            return;
        }
        if (auto a = get_if<Small>(&data_)) {
            int k = min(previous, int(a->size()));
            while (k < K_) selected_sum_ += SumT((*a)[k++]);
            while (k > K_) selected_sum_ -= SumT((*a)[--k]);
            refresh_boundary();
            return;
        }
        if (previous - K_ == 1 && boundary_) selected_sum_ -= SumT(*boundary_);
        else if (K_ - previous != 1) selected_sum_ = get<Tree>(data_).sum_k(K_);
        if (saved_rank_ == K_) swap_keys(saved_boundary_, boundary_);
        else {
            saved_boundary_ = boundary_;
            refresh_boundary();
        }
        saved_rank_ = previous;
        if (K_ - previous == 1) selected_sum_ += SumT(*boundary_);
    }

    void insert(const T& x) {
        assert(size() < numeric_limits<int>::max());
        saved_rank_ = -1;
        add(x);
        total_sum_ += SumT(x);
        if (!K_) return;
        if (K_ >= size()) selected_sum_ = total_sum_;
        else if (Compare{}(x, *boundary_)) {
            selected_sum_ -= SumT(*boundary_);
            selected_sum_ += SumT(x);
        } else return;
        if (K_ <= size()) refresh_boundary();
    }

    bool erase_one(const T& x) {
        if (!remove(x)) return false;
        saved_rank_ = -1;
        total_sum_ -= SumT(x);
        if (!K_) return true;
        if (K_ > size()) {
            selected_sum_ = total_sum_;
            boundary_.reset();
        } else if (!Compare{}(*boundary_, x)) {
            selected_sum_ -= SumT(x);
            refresh_boundary();
            selected_sum_ += SumT(*boundary_);
        }
        return true;
    }
};

#endif

/**
 * @brief 上位K個の和を管理する
 */
