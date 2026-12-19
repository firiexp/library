#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_WEIGHTED_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_DIAMETER_WEIGHTED_CPP

#include "diameter.cpp"

template<class T>
pair<T, pair<int, int>> tree_diameter_weighted(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter(g);
}

template<class T>
pair<T, vector<int>> tree_diameter_weighted_path(const vector<vector<pair<int, T>>> &g) {
    return tree_diameter_path(g);
}

#endif

/**
 * @brief 木の直径(重み付き)
 */
