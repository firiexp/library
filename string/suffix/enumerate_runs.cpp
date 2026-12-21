#ifndef FIRIEXP_LIBRARY_STRING_SUFFIX_ENUMERATE_RUNS_CPP
#define FIRIEXP_LIBRARY_STRING_SUFFIX_ENUMERATE_RUNS_CPP

#include "suffix_array_query.cpp"

struct Run {
    int period, l, r;
};

vector<Run> enumerate_runs(const string& s) {
    int n = (int)s.size();
    if (n <= 1) return {};
    SuffixArrayQuery forward(s), backward(string(s.rbegin(), s.rend()));
    struct Entry {
        int l, r;
        unsigned next;
    };
    vector<Entry> nodes;
    vector<unsigned> head;
    vector<int> down, up;
    auto emit = [&](int i, int j) {
        if (s[i] != s[j]) return;
        int p = j - i;
        int left = backward.lce(n - i, n - j);
        if (left >= p) return;
        int right = 1 + forward.lce(i + 1, j + 1);
        if (left + right < p) return;
        if ((int)head.size() <= p) head.resize(p + 1);
        nodes.push_back({i - left, j + right, head[p]});
        head[p] = (unsigned)nodes.size();
    };
    for (int i = n - 1; i >= 0; --i) {
        int rank = forward.suffix_rank(i);
        while (!down.empty() && rank < forward.suffix_rank(down.back())) down.pop_back();
        while (!up.empty() && rank > forward.suffix_rank(up.back())) up.pop_back();
        if (!down.empty()) emit(i, down.back());
        if (!up.empty()) emit(i, up.back());
        down.push_back(i);
        up.push_back(i);
    }
    vector<Run> result;
    result.reserve(nodes.size());
    for (int p = 1; p < (int)head.size(); ++p)
        for (unsigned j = head[p]; j; j = nodes[j - 1].next)
            result.push_back({p, nodes[j - 1].l, nodes[j - 1].r});
    return result;
}

#endif

/**
 * @brief 文字列のrun列挙
 */
