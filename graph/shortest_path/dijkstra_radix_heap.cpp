#ifndef FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_RADIX_HEAP_CPP
#define FIRIEXP_LIBRARY_GRAPH_SHORTEST_PATH_DIJKSTRA_RADIX_HEAP_CPP

#include "dijkstra.cpp"
#include "../../datastructure/heap/radixheap.cpp"

template<class T>
vector<T> dijkstra_radix_heap(int s, const vector<vector<edge<T>>> &g) {
    return dijkstra_detail::from_source<T, RadixHeap<T, int>>(
        s, g.size(), dijkstra_detail::neighbors(g));
}

template<class T>
DijkstraEdgeResult<T> dijkstra_radix_heap_restore(int s, int n, const vector<edge<T>> &edges) {
    return dijkstra_restore<T, RadixHeap<T, int>>(s, n, edges);
}

#endif

/**
 * @brief Dijkstra法(Radix Heap)
 */
