#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_AHOCORASICK_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_AHOCORASICK_CPP

template<int W, int start>
class AhoCorasick {
public:
    struct Node {
        array<int, W> to;
        int fail;
        int val;
    };
    explicit AhoCorasick() : v(1) {}
    vector<Node> v;
    vector<int> ord;
    int add(const string &s, int cur = 0){
        for (auto &&i : s) {
            if(!v[cur].to[i-start]) v[cur].to[i-start] = v.size(), v.emplace_back();
            cur = v[cur].to[i-start];
        }
        return cur;
    }

    void build() {
        v[0].fail = -1;
        ord.clear();
        ord.reserve(v.size());
        ord.push_back(0);
        for (int to : v[0].to) {
            if (to == 0) continue;
            v[to].fail = 0;
            ord.push_back(to);
        }
        for (size_t i = 1; i < ord.size(); ++i) {
            Node &node = v[ord[i]];
            const auto &fallback = v[node.fail].to;
            for (int c = 0; c < W; ++c) {
                int &to = node.to[c];
                if (to == 0) {
                    to = fallback[c];
                } else {
                    v[to].fail = fallback[c];
                    ord.push_back(to);
                }
            }
        }
    }
    inline int next(int x, char c){ return v[x].to[c-start]; }

    vector<long long> occurrence_counts(const string &text) const {
        vector<long long> counts(v.size());
        counts[0] = 1;
        int state = 0;
        for (char c : text) {
            state = v[state].to[c - start];
            ++counts[state];
        }
        for (int i = (int)ord.size() - 1; i > 0; --i) {
            int state = ord[i];
            counts[v[state].fail] += counts[state];
        }
        return counts;
    }
};

#endif

/**
 * @brief Aho-Corasick法
 */
