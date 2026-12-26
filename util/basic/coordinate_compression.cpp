#ifndef FIRIEXP_LIBRARY_UTIL_BASIC_COORDINATE_COMPRESSION_CPP
#define FIRIEXP_LIBRARY_UTIL_BASIC_COORDINATE_COMPRESSION_CPP

template<class T, bool indexed = false>
class CoordinateCompression {
    static_assert(!is_same_v<T, bool>);
    static constexpr bool integer = is_integral_v<T> && sizeof(T) <= 8;
    vector<T> values_;
    bool built = true;

    struct Index {
        vector<int> offsets;
        int shift = 0;
    };
    struct NoIndex {};
    conditional_t<indexed && integer, Index, NoIndex> buckets;

    int tail_size() const { return size() / 256; }

    static uint64_t key(T x) {
        uint64_t result = static_cast<uint64_t>(x);
        if constexpr (is_signed<T>::value) result ^= uint64_t(1) << 63;
        return result;
    }

    void sort_values() {
        if (values_.size() < 8192) {
            sort(values_.begin(), values_.end());
            return;
        }
        if (is_sorted(values_.begin(), values_.end())) return;
        auto [lo, hi] = minmax_element(values_.begin(), values_.end());
        uint64_t minimum = key(*lo), span = key(*hi) - minimum;
        int bucket_count = span < 65536 ? (int)span + 1 : 65536;
        vector<T> buffer(values_.size());
        vector<int> count(bucket_count);
        for (int shift = 0; span; shift += 16, span >>= 16) {
            fill(count.begin(), count.end(), 0);
            auto digit = [&](T x) {
                return ((key(x) - minimum) >> shift) & 65535;
            };
            for (T x : values_) ++count[digit(x)];
            int offset = 0;
            for (int& c : count) {
                int frequency = c;
                c = offset;
                offset += frequency;
            }
            for (T x : values_) buffer[count[digit(x)]++] = x;
            values_.swap(buffer);
        }
    }

    template<bool Upper>
    int locate(const T& x) const {
        int l = 0, r = size();
        if constexpr (indexed && integer) {
            if (!buckets.offsets.empty()) {
                int k = tail_size();
                if (x < values_[k]) r = k;
                else if (values_[r - 1 - k] < x) l = r - k;
                else {
                    const auto& offsets = buckets.offsets;
                    int b = (key(x) - key(values_[k])) >> buckets.shift;
                    l = offsets[b];
                    r = offsets[b + 1];
                }
            }
            if (r - l <= 8) {
                while (l < r && (Upper ? !(x < values_[l]) : values_[l] < x)) ++l;
                return l;
            }
        }
        if constexpr (Upper) return std::upper_bound(values_.begin() + l, values_.begin() + r, x) - values_.begin();
        else return std::lower_bound(values_.begin() + l, values_.begin() + r, x) - values_.begin();
    }

    static pair<int, int> make_range(int l, int r) {
        return {l, max(l, r)};
    }

public:
    CoordinateCompression() = default;

    explicit CoordinateCompression(vector<T> values) : values_(std::move(values)) {
        build();
    }

    void add(const T& x) {
        values_.push_back(x);
        built = false;
    }

    void build() {
        built = true;
        if constexpr (integer) sort_values();
        else sort(values_.begin(), values_.end());
        values_.erase(unique(values_.begin(), values_.end()), values_.end());
        if constexpr (indexed && integer) {
            buckets.offsets.clear();
            buckets.shift = 0;
            if (size() < 128) return;
            auto& [offsets, shift] = buckets;
            int k = tail_size();
            uint64_t lo = key(values_[k]), range = key(values_[size() - 1 - k]) - lo;
            while ((range >> shift) >= uint64_t(size())) ++shift;
            offsets.resize((range >> shift) + 2);
            offsets[0] = k;
            for (int i = k; i < size() - k; ++i) ++offsets[((key(values_[i]) - lo) >> shift) + 1];
            for (int i = 1; i < int(offsets.size()); ++i) offsets[i] += offsets[i - 1];
        }
    }

    int size() const {
        assert(built);
        return (int)values_.size();
    }

    int index(const T& x) const {
        int i = lower_bound(x);
        return i < size() && values_[i] == x ? i : -1;
    }

    const T& value(int i) const {
        assert(built && 0 <= i && i < (int)values_.size());
        return values_[i];
    }

    const T& operator[](int i) const { return value(i); }

    int lower_bound(const T& x) const {
        assert(built);
        return locate<false>(x);
    }

    int upper_bound(const T& x) const {
        assert(built);
        return locate<true>(x);
    }

    pair<int, int> range(const T& l, const T& r) const {
        return make_range(lower_bound(l), lower_bound(r));
    }

    pair<int, int> range_closed(const T& l, const T& r) const {
        return make_range(lower_bound(l), upper_bound(r));
    }

    pair<int, int> range_open(const T& l, const T& r) const {
        return make_range(upper_bound(l), lower_bound(r));
    }

    pair<int, int> range_open_closed(const T& l, const T& r) const {
        return make_range(upper_bound(l), upper_bound(r));
    }
};

#endif

/**
 * @brief 座標圧縮と区間変換
 */
