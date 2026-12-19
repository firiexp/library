#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_RADIX_HEAP_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_RADIX_HEAP_CPP

#include "dijkstra.cpp"
#include "../../datastructure/heap/radixheap.cpp"

template<class T>
vector<T> dijkstra_radix_heap(int s, const vector<vector<edge<T>>> &g) {
    static_assert(is_same_v<T, int> || is_same_v<T, long long>);
    return dijkstra_detail::from_source<T, RadixHeap<T, int>>(
        s, g.size(), dijkstra_detail::neighbors(g));
}

#endif

/**
 * @brief Dijkstra法(Radix Heap)
 */
