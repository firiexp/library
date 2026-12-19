#ifndef FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_DEQUE_CPP
#define FIRIEXP_LIBRARY_STRING_PALINDROME_PALINDROMIC_TREE_DEQUE_CPP

class PalindromicTreeDeque {
    static constexpr int block_size = 16;
    static_assert(UCHAR_MAX + 1 == block_size * block_size);
    static constexpr int odd = 0, even = 1;
    enum Side { front, back };

    struct Node {
        int len = 0, link = even, parent = odd, support = 0;
        std::map<unsigned char, int> next;
        std::array<int, block_size> block_owner{}, block_links{};
    };

    struct Position {
        unsigned char ch;
        int surface[2] = {even, even};
    };

    std::deque<Position> text;
    std::deque<Node> nodes;
    std::vector<int> free_nodes;

    Position &from_end(Side side, int offset) {
        return text[side == front ? offset : (int)text.size() - 1 - offset];
    }

    int direct_link(int v, unsigned char c) const {
        int owner = nodes[v].block_owner[c / block_size];
        return nodes[owner].block_links[c % block_size];
    }

    int extend(int parent, unsigned char c, Side side) {
        auto [it, inserted] = nodes[parent].next.try_emplace(c);
        if (!inserted) return it->second;

        int v;
        if (free_nodes.empty()) {
            v = nodes.size();
            nodes.emplace_back();
        } else {
            v = free_nodes.back();
            free_nodes.pop_back();
        }
        it->second = v;
        Node &node = nodes[v];
        node.parent = parent;
        node.len = nodes[parent].len + 2;
        int link = parent == odd ? even : nodes[direct_link(parent, c)].next.at(c);
        node.link = link;
        ++nodes[link].support;

        unsigned char before = from_end(side, nodes[link].len).ch;
        node.block_owner = nodes[link].block_owner;
        int block = before / block_size;
        node.block_links = nodes[node.block_owner[block]].block_links;
        node.block_owner[block] = v;
        node.block_links[before % block_size] = link;
        return v;
    }

    void push(Side side, unsigned char c) {
        int last = text.empty() ? even : from_end(side, 0).surface[side];
        if (side == front) text.push_front({c});
        else text.push_back({c});

        int outside = nodes[last].len + 1;
        int parent = outside < (int)text.size() && from_end(side, outside).ch == c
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

    void pop(Side side) {
        assert(!text.empty());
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
            nodes[nodes[v].parent].next.erase(end.ch);
            --nodes[link].support;
            free_nodes.push_back(v);
        }
        if (side == front) text.pop_front();
        else text.pop_back();
    }

public:
    PalindromicTreeDeque() : nodes(2) { nodes[odd].len = -1; }

    void push_front(char c) { push(front, c); }
    void push_back(char c) { push(back, c); }
    void pop_front() { pop(front); }
    void pop_back() { pop(back); }

    int distinct_count() const { return nodes.size() - free_nodes.size() - 2; }
    int longest_prefix() const { return text.empty() ? 0 : nodes[text.front().surface[front]].len; }
    int longest_suffix() const { return text.empty() ? 0 : nodes[text.back().surface[back]].len; }
};

#endif

/**
 * @brief 両端操作付き回文木
 */
