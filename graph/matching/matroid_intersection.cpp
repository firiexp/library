#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_MATROID_INTERSECTION_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_MATROID_INTERSECTION_CPP

template<class Independent1, class Independent2>
vector<int> matroid_intersection(int n, Independent1 independent1, Independent2 independent2) {
    constexpr int unvisited = -2;
    vector<int> selected, outside, candidate, queue;
    vector<int> position(n), parent(n);
    vector<bool> chosen(n);
    while (true) {
        selected.clear();
        outside.clear();
        for (int v = 0; v < n; ++v) {
            if (chosen[v]) {
                position[v] = selected.size();
                selected.push_back(v);
            } else {
                outside.push_back(v);
            }
        }

        fill(parent.begin(), parent.end(), unvisited);
        queue.clear();
        candidate = selected;
        candidate.push_back(0);
        for (int v : outside) {
            candidate.back() = v;
            if (independent1(as_const(candidate))) {
                parent[v] = -1;
                queue.push_back(v);
            }
        }

        int sink = -1;
        for (int head = 0; head < int(queue.size()); ++head) {
            int v = queue[head];
            candidate = selected;
            if (chosen[v]) {
                for (int u : outside) {
                    if (parent[u] != unvisited) continue;
                    candidate[position[v]] = u;
                    if (!independent1(as_const(candidate))) continue;
                    parent[u] = v;
                    queue.push_back(u);
                }
            } else {
                candidate.push_back(v);
                if (independent2(as_const(candidate))) {
                    sink = v;
                    break;
                }
                candidate.pop_back();
                for (int u : selected) {
                    if (parent[u] != unvisited) continue;
                    int i = position[u];
                    candidate[i] = v;
                    bool can_exchange = independent2(as_const(candidate));
                    candidate[i] = u;
                    if (!can_exchange) continue;
                    parent[u] = v;
                    queue.push_back(u);
                }
            }
        }
        if (sink == -1) return selected;
        for (int v = sink; v != -1; v = parent[v]) chosen[v] = !chosen[v];
    }
}

#endif

/**
 * @brief マトロイドの最大共通独立集合
 */
