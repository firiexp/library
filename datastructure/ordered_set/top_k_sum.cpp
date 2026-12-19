#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_TOP_K_SUM_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_TOP_K_SUM_CPP

template<class T, class SumT = long long, bool Largest = true>
class TopKSum {
private:
    multiset<T> selected_;
    multiset<T> other_;
    int K_ = 0;
    int total_size_ = 0;
    SumT total_sum_ = 0;
    SumT selected_sum_ = 0;

    static bool selected_before(const T& a, const T& b) {
        if constexpr (Largest) return a > b;
        else return a < b;
    }

    typename multiset<T>::iterator selected_boundary() {
        assert(!selected_.empty());
        if constexpr (Largest) return selected_.begin();
        else return prev(selected_.end());
    }

    typename multiset<T>::const_iterator selected_boundary() const {
        assert(!selected_.empty());
        if constexpr (Largest) return selected_.begin();
        else return prev(selected_.end());
    }

    typename multiset<T>::iterator other_best() {
        assert(!other_.empty());
        if constexpr (Largest) return prev(other_.end());
        else return other_.begin();
    }

    void move_selected_to_other() {
        auto it = selected_boundary();
        selected_sum_ -= (SumT)*it;
        other_.insert(selected_.extract(it));
    }

    void move_other_to_selected() {
        auto it = other_best();
        selected_sum_ += (SumT)*it;
        selected_.insert(other_.extract(it));
    }

    void rebalance() {
        int target = min(K_, total_size_);
        while ((int)selected_.size() > target) move_selected_to_other();
        while ((int)selected_.size() < target) move_other_to_selected();
        while (!selected_.empty() && !other_.empty()) {
            auto sit = selected_boundary();
            auto oit = other_best();
            T s = *sit;
            T o = *oit;
            if (!selected_before(o, s)) break;
            auto node = selected_.extract(sit);
            selected_.insert(other_.extract(oit));
            other_.insert(std::move(node));
            selected_sum_ += (SumT)o - (SumT)s;
        }
    }

public:
    explicit TopKSum() = default;

    explicit TopKSum(int K) : K_(K) {
        assert(K >= 0);
    }

    TopKSum(const TopKSum&) = default;

    friend void swap(TopKSum& a, TopKSum& b) noexcept(std::is_nothrow_swappable_v<multiset<T>> &&
                                                     std::is_nothrow_swappable_v<SumT>) {
        using std::swap;
        swap(a.selected_, b.selected_);
        swap(a.other_, b.other_);
        swap(a.K_, b.K_);
        swap(a.total_size_, b.total_size_);
        swap(a.total_sum_, b.total_sum_);
        swap(a.selected_sum_, b.selected_sum_);
    }

    TopKSum(TopKSum&& other) noexcept(noexcept(TopKSum()) && noexcept(swap(*this, other))) {
        swap(*this, other);
    }

    TopKSum& operator=(TopKSum other) noexcept(noexcept(swap(*this, other))) {
        swap(*this, other);
        return *this;
    }

    int k() const {
        return K_;
    }

    void set_k(int new_k) {
        assert(new_k >= 0);
        K_ = new_k;
        rebalance();
    }

    int size() const {
        return total_size_;
    }

    bool empty() const {
        return total_size_ == 0;
    }

    SumT total_sum() const {
        return total_sum_;
    }

    void insert(const T& x) {
        ++total_size_;
        total_sum_ += (SumT)x;
        if ((int)selected_.size() < K_) {
            selected_.insert(x);
            selected_sum_ += (SumT)x;
        } else if (selected_.empty()) {
            other_.insert(x);
        } else {
            T s = *selected_boundary();
            if (selected_before(x, s)) {
                selected_.insert(x);
                selected_sum_ += (SumT)x;
            } else {
                other_.insert(x);
            }
        }
        rebalance();
    }

    bool erase_one(const T& x) {
        auto it = selected_.find(x);
        if (it != selected_.end()) {
            selected_sum_ -= (SumT)x;
            selected_.erase(it);
        } else {
            it = other_.find(x);
            if (it == other_.end()) return false;
            other_.erase(it);
        }
        --total_size_;
        total_sum_ -= (SumT)x;
        rebalance();
        return true;
    }

    bool has_kth() const {
        return 1 <= K_ && K_ <= total_size_;
    }

    T kth() const {
        assert(has_kth());
        return *selected_boundary();
    }

    SumT sum_topk() const {
        return selected_sum_;
    }
};

#endif

/**
 * @brief 上位K個の和を管理する
 */
