#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_AUTOMATON_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_SUFFIX_AUTOMATON_CPP

template<int W, char start = 'a'>
struct SuffixAutomaton {
    static_assert(W > 0);
private:
    inline static constexpr bool direct = W <= 12;
    inline static constexpr int width = direct ? W : 3;
    inline static constexpr int alphabet = min(W, int(numeric_limits<unsigned char>::max()) + 1);

    static void check([[maybe_unused]] bool ok) {
#if defined(assert)
        assert(ok);
#elif defined(LOCAL)
        if (!ok) std::abort();
#endif
    }

    struct Direct {};
    struct Keys {
        inline static constexpr unsigned bits = numeric_limits<unsigned>::digits;
        unsigned mask[(alphabet + bits - 1) / bits]{};

        bool has(unsigned k) const { return mask[k / bits] >> (k % bits) & 1u; }
        void mark(unsigned k) { mask[k / bits] |= 1u << (k % bits); }

        int slot(unsigned k) const {
            auto count = [](unsigned x) { return (x != 0) + ((x & (x - 1)) != 0); };
            int i = count(mask[k / bits] & ((1u << (k % bits)) - 1));
            if constexpr (alphabet > bits)
                for (unsigned j = 0; j < k / bits; ++j) i += count(mask[j]);
            return i;
        }
    };

public:
    struct Node : conditional_t<direct, Direct, Keys> {
        int link, len, first_pos, to[width];
        Node(int link = -1, int len = 0): link(link), len(len), first_pos(len - 1) {
            fill(to, to + width, -1);
        }

        bool original() const { return len && first_pos + 1 == len; }
    };

    vector<Node> nodes;
    int last;

    struct SubstringMatch {
        int s_l, s_r, t_l, t_r;
    };

    SuffixAutomaton(): nodes(1), last(0) {}

    template<class T>
    explicit SuffixAutomaton(const T &s): SuffixAutomaton() {
        build(s);
    }

    void reserve(int n) {
        check(n >= 0);
        nodes.reserve(2ULL * n + 1);
        if constexpr (!direct) rows.reserve(min(n / 4, int(8LL * n / alphabet)));
    }

    static int ord(char c) {
        return c - start;
    }

    int next(int v, int k) const {
        check(0 <= v && v < int(nodes.size()) && 0 <= k && k < W);
        const auto &u = nodes[v];
        if constexpr (direct) return u.to[k];
        else {
            if (k >= alphabet || !u.has(k)) return -1;
            if (u.to[0] < -1) return rows[-2 - u.to[0]].to[k];
            return u.to[1] < 0 ? u.to[0] : u.to[u.slot(k)];
        }
    }

    int add(char c) {
        if (!direct && seen) {
            seen = stride = 0;
            go.clear();
            column.clear();
        }
        skip.clear();
        occurrence_begin.clear();
        int k = ord(c);
        check(0 <= k && k < W);
        check(nodes.size() < numeric_limits<int>::max());
        int cur = nodes.size();
        nodes.emplace_back(0, nodes[last].len + 1);
        int p = last;
        if constexpr (!direct) {
            nodes[p].mark(k);
            nodes[p].to[0] = cur;
            p = nodes[p].link;
        }
        for (; p >= 0; p = nodes[p].link) {
            int &to = edge(p, k);
            if (to == -1) {
                if constexpr (!direct) nodes[p].mark(k);
                to = cur;
                continue;
            }
            int q = to, len = nodes[p].len + 1;
            if (nodes[q].len == len) {
                nodes[cur].link = q;
                break;
            }
            check(nodes.size() < numeric_limits<int>::max());
            int clone = nodes.size();
            to = clone;
            for (int u = nodes[p].link; u >= 0; u = nodes[u].link) {
                int &e = edge(u, k);
                if (e != q) break;
                e = clone;
            }
            auto &copy = nodes.emplace_back(nodes[q]);
            copy.len = len;
            if constexpr (!direct) {
                if (copy.to[0] < -1) {
                    rows.push_back(rows[-2 - copy.to[0]]);
                    copy.to[0] = -1 - int(rows.size());
                }
            }
            nodes[q].link = nodes[cur].link = clone;
            break;
        }
        distinct += nodes[cur].len - nodes[nodes[cur].link].len;
        last = cur;
        return cur;
    }

    template<class T>
    void build(const T &s) {
        if (nodes.size() == 1) reserve(s.size());
        for (auto &&c : s) add(c);
    }

    template<class T, class F>
    void scan(const T &t, F visit) const {
        int v = 0, length = 0, end = 0;
        if constexpr (!direct) {
            if (nodes.size() <= 65535 && go.empty()) prepare_scan(size_hint(t, 0));
            if (!go.empty()) {
                for (char c : t) {
                    ++end;
                    unsigned k = ord(c);
                    if (k >= alphabet || !column[k]) {
                        v = length = 0;
                        continue;
                    }
                    auto step = go[v * stride + column[k]];
                    v = step.to;
                    length = min(length + 1, int(step.len));
                    visit(v, length, end);
                }
                return;
            }
        }
        for (char c : t) {
            ++end;
            unsigned k = ord(c);
            if (k >= alphabet) {
                v = length = 0;
                continue;
            }
            int to;
            while (v && (to = next(v, k)) < 0) {
                v = nodes[v].link;
                length = nodes[v].len;
            }
            if (!v) to = next(0, k);
            if (to >= 0) {
                v = to;
                visit(v, ++length, end);
            }
        }
    }

    template<class T>
    SubstringMatch longest_common_substring(const T &t) const {
        SubstringMatch result{0, 0, 0, 0};
        scan(t, [&](int v, int length, int end) {
            if (length > result.s_r - result.s_l) {
                int r = nodes[v].first_pos + 1;
                result = {r - length, r, end - length, end};
            }
        });
        return result;
    }

    long long count_distinct_substrings() const {
        return distinct;
    }

    optional<pair<int, int>> kth_substring(long long k) const {
        if (k < 0 || k >= distinct) return nullopt;
        int leaves = nodes[last].len - nodes[nodes[last].link].len;
        if (skip.empty()) {
            for (auto &side : sides) {
                side.ranges.clear();
                side.stack.clear();
                side.count = 0;
            }
            skip.assign(nodes.size(), last);
            for (int v = 1; v < (int)nodes.size(); ++v) {
                int u = nodes[v].link;
                if (nodes[u].len < leaves) skip[u] = -1;
            }
        }
        long long from_end = distinct - 1 - k;
        bool reverse = from_end - sides[1].count < k - sides[0].count;
        Side &side = sides[reverse];
        if (reverse) k = from_end;
        while (side.count <= k) extend_index(side, reverse, leaves);
        auto it = upper_bound(side.ranges.begin(), side.ranges.end(), k,
                              [](long long x, const Range &r) { return x < r.limit; });
        int offset = int(it->limit - k);
        int r = reverse ? it->begin + it->common + offset : nodes[last].len - offset + 1;
        return pair<int, int>{it->begin, r};
    }

    vector<int> order_by_length() const {
        int max_len = nodes[last].len;
        vector<int> cnt(max_len + 1);
        for (auto &&node : nodes) cnt[node.len]++;
        for (int i = 1; i <= max_len; ++i) cnt[i] += cnt[i - 1];
        vector<int> ord(nodes.size());
        for (int i = (int)nodes.size() - 1; i >= 0; --i) {
            ord[--cnt[nodes[i].len]] = i;
        }
        return ord;
    }

    vector<int> substring_occurrences() const {
        vector<int> cnt(nodes.size());
        for (int i = 0; i < (int)nodes.size(); ++i) cnt[i] = nodes[i].original();
        auto ord = order_by_length();
        for (int i = (int)ord.size() - 1; i >= 1; --i) {
            int v = ord[i];
            cnt[nodes[v].link] += cnt[v];
        }
        return cnt;
    }

    template<class Emit>
    void for_each_occurrence(string_view pattern, Emit &&emit) const {
        if (pattern.empty()) {
            for (int i = 0; i <= nodes[last].len; ++i) emit(i);
            return;
        }
        if (pattern.size() > size_t(nodes[last].len)) return;
        int v = 0;
        for (char c : pattern) {
            int k = ord(c);
            if (k < 0 || k >= W) return;
            v = next(v, k);
            if (v == -1) return;
        }
        if (occurrence_begin.empty()) prepare_occurrences();
        for (int i = occurrence_begin[v]; i < occurrence_end[v]; ++i)
            emit(occurrence_positions[i] + 1 - int(pattern.size()));
    }

private:
    template<class T>
    static auto size_hint(const T &t, int) -> decltype(size_t(std::size(t))) { return size_t(std::size(t)); }
    template<class T>
    static size_t size_hint(const T &, long) { return 0; }

    using Small = unsigned short;
    struct Step { Small to, len; };
    mutable vector<Step> go;
    mutable vector<int> column;
    mutable size_t seen = 0;
    mutable int stride = 0;

    void prepare_scan(size_t size) const {
        constexpr size_t cap = 524288;
        seen = min(cap, seen + min(cap, size));
        if (seen < 4 * nodes.size()) return;
        if (!stride) {
            stride = 1;
            column.assign(alphabet, 0);
            for (int k = 0; k < alphabet; ++k)
                if (next(0, k) >= 0) column[k] = stride++;
        }
        if (stride > 64 || nodes.size() * stride > seen) return;
        int key[alphabet + 1];
        for (int k = 0; k < alphabet; ++k) key[column[k]] = k;
        go.resize(nodes.size() * stride);
        for (int u : order_by_length()) {
            auto row = go.data() + u * stride;
            if (u) copy_n(go.data() + nodes[u].link * stride, stride, row);
            for (int k = 1; k < stride; ++k) {
                int to = next(u, key[k]);
                if (to >= 0) row[k] = {Small(to), Small(nodes[u].len + 1)};
            }
        }
    }

    struct Row {
        int to[alphabet];
        Row() { fill(to, to + alphabet, -1); }
    };
    vector<Row> rows;
    long long distinct = 0;

    int &edge(int v, int k) {
        auto &u = nodes[v];
        if constexpr (direct) return u.to[k];
        else {
            if (u.to[0] < -1) return rows[-2 - u.to[0]].to[k];
            if (u.has(k)) return u.to[u.slot(k)];
            if (u.to[width - 1] == -1) {
                int i = u.slot(k);
                for (int j = width - 1; j > i; --j) u.to[j] = u.to[j - 1];
                u.to[i] = -1;
                return u.to[i];
            }
            auto &row = rows.emplace_back().to;
            for (int i = 0, j = 0; i < alphabet; ++i) {
                if (u.has(i)) row[i] = u.to[j++];
            }
            u.to[0] = -1 - int(rows.size());
            return row[k];
        }
    }

    struct Range {
        long long limit;
        int begin, common;
    };
    struct Side {
        vector<pair<int, int>> stack;
        vector<Range> ranges;
        long long count = 0;
    };
    mutable vector<int> skip;
    mutable vector<int> occurrence_begin, occurrence_end, occurrence_positions;
    mutable Side sides[2];

    void extend_index(Side &side, bool reverse, int leaves) const {
        int n = nodes[last].len;
        if (side.ranges.empty()) {
            side.stack.reserve(leaves);
            side.ranges.reserve(leaves);
            side.stack.emplace_back(0, 0);
        }
        auto [v, len] = side.stack.back();
        side.stack.pop_back();
        int common = max(0, len - 1);
        int prev = -1;
        while (true) {
            if (skip[v] >= 0) {
                len += nodes[skip[v]].first_pos - nodes[v].first_pos;
                v = skip[v];
            }
            int child = -1;
            size_t pending = side.stack.size();
            if (v != last) {
                for (int i = 0; i < alphabet; ++i) {
                    int to = next(v, reverse ? i : alphabet - i - 1);
                    if (to < 0) continue;
                    if (child != -1) side.stack.emplace_back(child, len + 1);
                    child = to;
                }
            }
            if (v == last || side.stack.size() > pending) {
                while (prev >= 0) {
                    int u = skip[prev];
                    skip[prev] = v;
                    prev = u;
                }
                if (v == last) break;
            } else {
                skip[v] = prev;
                prev = v;
            }
            v = child;
            ++len;
        }
        if (reverse) common = side.stack.empty() ? 0 : side.stack.back().second - 1;
        side.count += len - common;
        side.ranges.push_back({side.count, n - len, common});
    }

    void prepare_occurrences() const {
        int n = nodes.size();
        vector<int> head(n, -1), next(n, -1), stack{0};
        for (int v = 1; v < n; ++v) {
            int p = nodes[v].link;
            next[v] = head[p];
            head[p] = v;
        }
        occurrence_begin.resize(n);
        occurrence_end.resize(n);
        occurrence_positions.clear();
        occurrence_positions.reserve(nodes[last].len);
        stack.reserve(n);
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            if (v < 0) {
                occurrence_end[~v] = occurrence_positions.size();
                continue;
            }
            occurrence_begin[v] = occurrence_positions.size();
            if (nodes[v].original()) occurrence_positions.push_back(nodes[v].first_pos);
            stack.push_back(~v);
            for (int u = head[v]; u != -1; u = next[u]) stack.push_back(u);
        }
    }
};

#endif

/**
 * @brief Suffix Automaton
 */
