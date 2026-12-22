#define STANDALONE

#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
template<class T> constexpr T INF = ::numeric_limits<T>::max() / 32 * 15 + 208;
using ll = long long;
using uint = unsigned;
using ull = unsigned long long;

#include <charconv>
#include "../util/basic/fastio.cpp"

#include "../math/modular/modint.cpp"
#include "../fps/core/ntt.cpp"
#include "../fps/recurrence/nth_term.cpp"
#include "../fps/recurrence/linear_recurrence.cpp"
#include "../string/automaton/count_words.cpp"

#include "../flow/max_flow/maxflow_lower_bound.cpp"
#include "../flow/min_cut/project_selection_problem.cpp"
#include "../flow/min_cut/gomory_hu_tree.cpp"
#include "../flow/max_flow/dinic.cpp"

#include "../datastructure/range_query_2d/point_add_rectangle_sum.cpp"
#include "../datastructure/range_query_2d/static_rectangle_sum.cpp"

#include "../datastructure/segmenttree/segtree.cpp"
#include "../datastructure/range_statistics/static_range_mex.cpp"
#include "../datastructure/segmenttree/sortable_segtree.cpp"
#include "../datastructure/ordered_set/fast_set.cpp"
#include "../datastructure/ordered_set/order_statistic_tree.cpp"
#include "../datastructure/range_statistics/point_set_range_frequency.cpp"

#include "../graph/shortest_path/dijkstra.cpp"
#include "../graph/shortest_path/bfs01.cpp"
#include "../graph/shortest_path/bellman_ford.cpp"

#include "../graph/directed/scc.cpp"
#include "../graph/directed/twosat.cpp"
#include "../graph/directed/offline_reachability.cpp"

#include "../graph/connectivity/biconnected_components.cpp"
#include "../graph/connectivity/block_cut_tree.cpp"
#include "../graph/connectivity/vertex_failure_connectivity.cpp"

#include "../graph/matching/hopcroft_karp.cpp"
#include "../graph/matching/bipartite_maximum_matching_edges.cpp"
#include "../graph/matching/bipartite_minimum_edge_cover.cpp"
#include "../graph/matching/dag_minimum_path_cover.cpp"
#include "../graph/matching/bipartite_matching_lexmin.cpp"

#include "../math/prime/linear_sieve.cpp"
#include "../math/modular/powk_all.cpp"
#include "../math/prime/get_prime.cpp"
#include "../math/prime/get_prime_wheel.cpp"
#include "../math/prime/get_prime_exact_div.cpp"
#include "../math/convolution/gcd_transform.cpp"
#include "../math/prime/primefactor.cpp"
#include "../math/prime/miller_rabin.cpp"
#include "../math/prime/primefactor_ll.cpp"

#include "../math/combinatorics/binom_mod.cpp"
#include "../math/combinatorics/binom_mod_prime_power.cpp"
#include "../math/integer/floor_sum.cpp"
#include "../math/integer/count_mod_linear.cpp"
#include "../math/modular_equation/mod_sqrt.cpp"
#include "../math/integer/two_square_sum.cpp"
#include "../util/basic/rle.cpp"

#include "../math/linear_algebra/matrix.cpp"
#include "../math/internal/fixed_mod_dot_product.cpp"
#include "../math/linear_algebra/squarematrix_mint.cpp"
#include "../math/internal/fixed_mod_dot_product.cpp"

#include "../geometry/polygon/dualgraph.cpp"
#include "../geometry/convex/half_plane_intersection.cpp"

#include "../tree/path/lca.cpp"
#include "../tree/subtree/auxtree.cpp"
#include "../tree/path/hld.cpp"

void check_composed_libraries() {
    static_assert(FixedModDotProduct<MOD>::batch == matrix_product_detail::FixedModDotProduct<MOD>::batch);
    assert(get_prime(10) == vector<int>({2, 3, 5, 7}));
    assert(get_prime_exact_div(10).size() == 4);
    assert(prime_factor(360) == vector<int>({2, 2, 2, 3, 3, 5}));
    assert(prime_factor_trial(360) == prime_factor(360));
    vector<int> multiples{0, 1, 2, 3, 4};
    gcd_transform(multiples);
    assert(multiples == vector<int>({0, 10, 6, 3, 4}));
    gcd_itransform(multiples);
    assert(multiples == vector<int>({0, 1, 2, 3, 4}));

    edge<ll> adjacent(1, 0), directed(1, 2, 1);
    assert(adjacent.from == -1 && adjacent.to == 1 && adjacent.cost == 0);
    assert(directed.from == 1 && int(directed) == 2 && directed.cost == 1);
    vector<vector<edge<ll>>> g(3);
    g[0].push_back(adjacent);
    g[1].push_back(directed);
    const vector<edge<ll>> es = {{0, 1, 0}, directed};
    vector<ll> expected = {0, 0, 1};
    assert(dijkstra(0, g) == expected);
    assert(dijkstra_restore(0, 3, es).dist == expected);
    assert(bfs01(0, g) == expected);
    assert(bellman_ford(0, 3, es) == expected);
    assert(bellman_ford_negative_loop(0, 3, es) == expected);

    SCC scc(3);
    scc.add_edge(0, 1);
    scc.add_edge(1, 0);
    scc.add_edge(1, 2);
    int count = scc.build();
    assert(count == 2);
    assert(scc[0] == scc[1] && scc[1] < scc[2]);
    auto successors = scc.G_out[scc[0]];
    assert(successors.size() == 1 && successors[0] == scc[2]);
    TwoSAT sat(2);
    sat.add_or(0, 0);
    sat.add_if(0, 1);
    assert(sat.build() == vector<int>({1, 1}));
    sat.add_or(sat.negate(1), sat.negate(1));
    assert(sat.build().empty());

    HeavyLightDecomposition hld(3);
    BiconnectedComponents bcc(3);
    BlockCutTree bct(3);
    AuxTree virtual_tree(3);
    for (int v = 1; v < 3; ++v) {
        hld.add_edge(0, v);
        bcc.add_edge(0, v);
        bct.add_edge(0, v);
        virtual_tree.add_edge(0, v);
    }
    hld.build();
    assert(hld.lca(1, 2) == 0);
    assert(hld.subtree(0) == make_pair(0, 3));
    assert(hld.subtree(0, true) == make_pair(1, 3));
    assert(bcc.build() == 2);
    assert(bct.build() == 3 && bct.is_articulation[0]);
    assert(bcc.bcc_edges.size() == 2 && bct.bcc.bcc_edges.empty());
    virtual_tree.build();
    assert(virtual_tree.lca(1, 2) == 0);
    auto tree = virtual_tree.make({1, 2});
    assert(tree.root == 0);
    sort(tree.vertices.begin(), tree.vertices.end());
    assert(tree.vertices == vector<int>({0, 1, 2}));
}

int main() {
    check_composed_libraries();
}
