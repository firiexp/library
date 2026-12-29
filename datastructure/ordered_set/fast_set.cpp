#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_FAST_SET_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_ORDERED_SET_FAST_SET_CPP

class FastSet {
    using Word = unsigned long long;
    static_assert(numeric_limits<Word>::digits == 64);
    static constexpr int levels = (numeric_limits<int>::digits + 5) / 6;
    [[maybe_unused]] int n;
    int height = 0;
    unsigned start[levels + 1] = {};
    vector<Word> words;

    template<bool Forward>
    static int position(Word w) {
#if defined(__GNUC__) || defined(__clang__)
        if constexpr (Forward) return __builtin_ctzll(w);
        else return 63 - __builtin_clzll(w);
#else
        int i = Forward ? 0 : 63;
        while (!((w >> i) & 1)) i += Forward ? 1 : -1;
        return i;
#endif
    }

    template<bool Forward>
    int find(unsigned x) const {
        unsigned base = 0;
        for (int h = 0; h < height; base = start[++h]) {
            unsigned i = x / 64, bit = x % 64;
            Word w = words[base + i];
            if constexpr (Forward) w &= ~0ULL << bit;
            else w &= ~0ULL >> (63 - bit);
            if (w) {
                x = i * 64 + position<Forward>(w);
                while (h) {
                    Word child = words[start[--h] + x];
                    x = x * 64 + position<Forward>(child);
                }
                return x;
            }
            if constexpr (Forward) x = i + 1;
            else {
                if (i == 0) break;
                x = i - 1;
            }
        }
        return -1;
    }

    template<bool Insert>
    void update(int x) {
        assert(0 <= x && x < n);
        unsigned i = x;
        int h = 0;
        do {
            Word &w = words[start[h] + i / 64];
            Word old = w, mask = 1ULL << (i % 64);
            if constexpr (Insert) w |= mask;
            else w &= ~mask;
            if (old != (Insert ? 0 : mask)) break;
            i /= 64;
        } while (++h < height);
    }

    template<class F, size_t... I>
    static Word pack(F &present, unsigned base, index_sequence<I...>) {
        Word w = 0;
        ((w |= Word(bool(present(base + unsigned(I)))) << I), ...);
        return w;
    }

public:
    explicit FastSet(int n) : n(n) {
        assert(n >= 0);
        unsigned size = n;
        while (size) {
            size = (size + 63) / 64;
            start[height + 1] = start[height] + size + 1;
            ++height;
            if (size == 1) break;
        }
        words.resize(start[height]);
    }

    template<class F>
    FastSet(int n, F present) : FastSet(n) {
        unsigned full = unsigned(n) / 64;
        for (unsigned i = 0; i < full; ++i)
            words[i] = pack(present, i * 64, make_index_sequence<64>{});
        for (unsigned i = full * 64; i < unsigned(n); ++i)
            words[full] |= Word(bool(present(i))) << (i % 64);
        for (int h = 1; h < height; ++h)
            for (unsigned i = 0; i < start[h] - start[h - 1] - 1; ++i)
                words[start[h] + i / 64] |= Word(words[start[h - 1] + i] != 0) << (i % 64);
    }

    explicit FastSet(const vector<bool> &present)
        : FastSet((int)present.size(), [&](unsigned i) { return present[i]; }) {}

    bool contains(int x) const {
        assert(0 <= x && x < n);
        return (words[unsigned(x) / 64] >> (unsigned(x) % 64)) & 1;
    }

    void insert(int x) { update<true>(x); }
    void erase(int x) { update<false>(x); }

    int next(int x) const {
        assert(0 <= x && x <= n);
        return find<true>(x);
    }

    int prev(int x) const {
        assert(-1 <= x && x < n);
        return x == -1 ? -1 : find<false>(x);
    }
};

#endif

/**
 * @brief 整数集合の前後検索(FastSet)
 */
