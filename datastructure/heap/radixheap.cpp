#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_RADIXHEAP_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_HEAP_RADIXHEAP_CPP

template <class K, class V>
class RadixHeap {
    static constexpr int bit_length = sizeof(K)*8;
    K last;
    size_t sz, cnt;
    int first = 0;

    struct BucketMinimum {
        size_t scanned = 0, index = 0;
    };
    array<BucketMinimum, bit_length> minima;
    array<vector<pair<K, V>>, bit_length> v;
    static inline int bsr(int x){
        return x ? bit_length-__builtin_clz(x) : 0;
    }
    static inline int bsr(long long x){
        return x ? bit_length-__builtin_clzll(x) : 0;
    }

    int first_bucket() {
        while (v[first].empty()) ++first;
        return first;
    }

    size_t minimum_index(int i) {
        const auto &bucket = v[i];
        auto &minimum = minima[i];
        for (size_t j = minimum.scanned; j < bucket.size(); ++j) {
            if (bucket[j].first < bucket[minimum.index].first) minimum.index = j;
        }
        minimum.scanned = bucket.size();
        return minimum.index;
    }
public:
    RadixHeap() : last(0), sz(0), cnt(0) {}
    void emplace(K x, V val){
        int i = bsr(x ^ last);
        v[i].emplace_back(x, val);
        first = min(first, i);
        sz++;
    }

    pair<K, V> top() {
        int i = first_bucket();
        return v[i][i == 0 ? cnt : minimum_index(i)];
    }

    void pop() {
        if (v[0].empty()) {
            int i = first_bucket();
            auto &bucket = v[i];
            last = bucket[minimum_index(i)].first;
            for (const auto &x : bucket) v[bsr(x.first ^ last)].push_back(x);
            bucket.clear();
            minima[i] = {};
            first = 0;
        }
        sz--;
        cnt++;
        auto &bucket = v[0];
        if (cnt == bucket.size()) {
            bucket.clear();
            cnt = 0;
        } else if (cnt >= bucket.size() - cnt) {
            if constexpr (is_move_assignable<pair<K, V>>::value) {
                bucket.erase(bucket.begin(), bucket.begin() + cnt);
            } else {
                vector<pair<K, V>> rest;
                rest.reserve(bucket.capacity());
                for (size_t i = cnt; i < bucket.size(); ++i) rest.push_back(bucket[i]);
                bucket.swap(rest);
            }
            cnt = 0;
        }
    }

    size_t size() const { return sz; }
    bool empty() const { return !sz; }
};

#endif

/**
 * @brief Radix Heap
 */
