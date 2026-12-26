#ifndef FIRIEXP_LIBRARY_STRING_INTERNAL_DFA_TABLE_CPP
#define FIRIEXP_LIBRARY_STRING_INTERNAL_DFA_TABLE_CPP

template<int W>
struct DFA {
    vector<array<int, W>> next;
    vector<char> accept;
    int initial = -1;
};

#endif

/**
 * @brief 有限オートマトンの遷移表
 */
