#ifndef FIRIEXP_LIBRARY_TREE_STRUCTURE_CARTESIAN_TREE_CPP
#define FIRIEXP_LIBRARY_TREE_STRUCTURE_CARTESIAN_TREE_CPP

struct CartesianTree {
    int root;
    vector<int> parent, left, right;
};

template<bool children = true, class T>
CartesianTree cartesian_tree(const vector<T> &a) {
    assert(a.size() <= size_t(numeric_limits<int>::max()));
    int n = a.size();
    int m = children ? n : 0;
    CartesianTree tree{-1, vector<int>(n, -1), vector<int>(m, -1), vector<int>(m, -1)};
    for (int i = 0; i < n; ++i) {
        int p = i - 1, last = -1;
        while (p != -1 && a[i] < a[p]) {
            last = p;
            p = tree.parent[p];
        }
        if constexpr (children) tree.left[i] = last;
        if (last != -1) tree.parent[last] = i;
        tree.parent[i] = p;
        if (p == -1) tree.root = i;
        else if constexpr (children) tree.right[p] = i;
    }
    return tree;
}

#endif

/**
 * @brief Cartesian Tree
 */
