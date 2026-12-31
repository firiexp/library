#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_DEQUE_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_DEQUE_CPP

class PalindromicTreeDeque {
    static constexpr int block_size = 16;
    static_assert(UCHAR_MAX + 1 == block_size * block_size);
    static constexpr int odd = 0, even = 1;
    enum Side { front, back };

    struct Node {
        int len = 0, link = even, parent = odd, support = 0;
        int next = 0, tail = 0;
        unsigned char label = 0, before = 0;
    };

    struct Entry {
        int node, next;
    };

    struct Row {
        std::array<int, block_size> dest{};
        int size = 0;
    };

    struct Position {
        unsigned char ch;
        int surface[2] = {even, even};
    };

    std::vector<Position> text;
    unsigned start = 0, length = 0;
    std::vector<Node> nodes;
    std::vector<Entry> extra;
    int free_entry = 0;
    std::vector<Row> rows;
    int free_node = 0, free_row = 0, distinct = 0;

    unsigned index(Side side, unsigned offset) const {
        unsigned i = side == front ? offset : length - 1 - offset;
        return (start + i) & (text.size() - 1);
    }

    Position &from_end(Side side, unsigned offset) {
        return text[index(side, offset)];
    }

    int longest(Side side) const {
        return length == 0 ? 0 : nodes[text[index(side, 0)].surface[side]].len;
    }

    void grow() {
        std::vector<Position> buf;
        unsigned capacity = length ? 2 * length : 1;
        buf.reserve(capacity);
        unsigned split = length ? start & (length - 1) : 0;
        buf.insert(buf.end(), text.begin() + split, text.end());
        buf.insert(buf.end(), text.begin(), text.begin() + split);
        buf.resize(capacity);
        text.swap(buf);
        start = 0;
    }

    int direct_link(int v, unsigned char c) const {
        if (nodes[v].before == c) return nodes[v].link;
        int i = nodes[v].tail;
        while (i < 0) {
            int w = extra[-i].node;
            if (nodes[w].before == c) return nodes[w].link;
            i = extra[-i].next;
        }
        return nodes[i].before == c ? nodes[i].link : odd;
    }

    int prepend(int v, int tail) {
        if (!free_entry) {
            assert(extra.size() < std::size_t(INT_MAX));
            extra.push_back({v, tail});
            return 1 - int(extra.size());
        }
        int i = free_entry;
        free_entry = extra[i].next;
        extra[i] = {v, tail};
        return -i;
    }

    int inherit(int link, unsigned char c) {
        if (link == even) return 0;
        if (nodes[link].before == c) return nodes[link].tail;
        int tail = link, i = nodes[link].tail;
        while (i < 0) {
            int w = extra[-i].node;
            if (nodes[w].before != c) tail = prepend(w, tail);
            i = extra[-i].next;
        }
        if (i && nodes[i].before != c) tail = prepend(i, tail);
        return tail;
    }

    void release(int i) {
        while (i < 0) {
            int next = extra[-i].next;
            extra[-i].next = free_entry;
            free_entry = -i;
            i = next;
        }
    }

    int new_row(int digit, int u) {
        int row = free_row;
        if (row) {
            free_row = rows[row].size;
        } else {
            assert(rows.size() < std::size_t(INT_MAX));
            row = rows.size();
            rows.emplace_back();
        }
        rows[row].size = 1;
        rows[row].dest[digit] = u;
        return row;
    }

    int transition(int v, unsigned char c) const {
        int x = nodes[v].next;
        if (x < 0) x = rows[-x].dest[c / block_size];
        if (x < 0) return rows[-x].dest[c % block_size];
        return x && nodes[x].label == c ? x : 0;
    }

    template<bool adding, int scale = block_size>
    int change_transition(int x, int u) {
        if (x >= 0) {
            if constexpr (!adding) return 0;
            if (x == 0) return u;
            x = -new_row(nodes[x].label / scale % block_size, x);
        }
        int c = nodes[u].label / scale % block_size;
        int child = adding ? u : 0;
        if constexpr (scale == block_size) child = change_transition<adding, 1>(rows[-x].dest[c], u);
        Row &row = rows[-x];
        row.dest[c] = child;
        row.size += adding ? 1 : -1;
        if (row.size) return x;
        row.size = free_row;
        free_row = -x;
        return 0;
    }

    int extend(int parent, unsigned char c, Side side) {
        int found = transition(parent, c);
        if (found) return found;

        int v;
        if (!free_node) {
            assert(nodes.size() < std::size_t(INT_MAX));
            v = nodes.size();
            nodes.emplace_back();
        } else {
            v = free_node;
            free_node = nodes[v].parent;
        }
        ++distinct;
        Node &node = nodes[v];
        assert(node.support == 0 && node.next == 0);
        node.label = c;
        int &next = nodes[parent].next;
        next = change_transition<true>(next, v);
        node.parent = parent;
        node.len = nodes[parent].len + 2;
        int link = parent == odd ? even : transition(direct_link(parent, c), c);
        assert(link >= even && nodes[link].len < node.len);
        node.link = link;
        ++nodes[link].support;

        node.before = from_end(side, nodes[link].len).ch;
        node.tail = inherit(link, node.before);
        return v;
    }

    template<Side side>
    void push(unsigned char c) {
        assert(length < unsigned(INT_MAX));
        int last = length == 0 ? even : from_end(side, 0).surface[side];
        if (length == text.size()) grow();
        if (side == front) --start;
        ++length;
        from_end(side, 0) = {c};

        int outside = nodes[last].len + 1;
        int parent = outside < (int)length && from_end(side, outside).ch == c
                   ? last : direct_link(last, c);
        int v = extend(parent, c, side);
        ++nodes[v].support;

        int len = nodes[v].len, link = nodes[v].link;
        from_end(side, 0).surface[side] = v;
        from_end(side, len - 1).surface[1 - side] = v;
        if (link != even) {
            int &covered = from_end(side, len - nodes[link].len).surface[side];
            if (covered == link) covered = even;
        }
    }

    template<Side side>
    void pop() {
        assert(length);
        const Position &end = from_end(side, 0);
        int v = end.surface[side], len = nodes[v].len, link = nodes[v].link;
        int &opposite = from_end(side, len - 1).surface[1 - side];
        opposite = even;
        if (link != even) {
            int &exposed = from_end(side, len - nodes[link].len).surface[side];
            if (nodes[exposed].len < nodes[link].len) {
                exposed = link;
                opposite = link;
            }
        }
        if (--nodes[v].support == 0) {
            int &next = nodes[nodes[v].parent].next;
            next = change_transition<false>(next, v);
            if (nodes[v].tail != nodes[link].tail) release(nodes[v].tail);
            --nodes[link].support;
            nodes[v].parent = free_node;
            free_node = v;
            --distinct;
        }
        if (side == front) ++start;
        --length;
    }

public:
    PalindromicTreeDeque() : nodes(2), extra(1), rows(1) {
        nodes[odd].len = -1;
        nodes[odd].link = nodes[even].link = odd;
    }

    void push_front(char c) { push<front>(c); }
    void push_back(char c) { push<back>(c); }
    void pop_front() { pop<front>(); }
    void pop_back() { pop<back>(); }

    int distinct_count() const { return distinct; }
    int longest_prefix() const { return longest(front); }
    int longest_suffix() const { return longest(back); }
};

#endif

/**
 * @brief 両端操作付き回文木
 */
