#ifndef FIRIEXP_LIBRARY_GRAPH_MATCHING_MATROID_INTERSECTION_CPP
#define FIRIEXP_LIBRARY_GRAPH_MATCHING_MATROID_INTERSECTION_CPP

template<class Independent1, class Independent2>
vector<int> matroid_intersection(int n, Independent1&& independent1, Independent2&& independent2) {
    vector<int> selected, level(n);
    auto prepare = [&](auto& independent) {
        return [&, candidate = vector<int>()](int k, int keep = 0) mutable {
            auto first = selected.cbegin();
            if constexpr (std::is_invocable_v<decltype(independent), decltype(first), decltype(first)>) {
                return independent(first, first + k);
            } else {
                candidate.resize(keep);
                candidate.insert(candidate.end(), first + keep, first + k);
                return [&](int v) {
                    candidate.push_back(v);
                    bool ok = independent(as_const(candidate));
                    candidate.pop_back();
                    return ok;
                };
            }
        };
    };
    auto left = prepare(independent1);
    auto right = prepare(independent2);
    for (int v = 0; v < n;) {
        int r = (int)selected.size(), keep = max(0, r - 1);
        auto accept1 = left(r, keep);
        auto accept2 = right(r, keep);
        while (v < n) {
            int x = v++;
            if (!accept1(x)) level[x] = 1;
            else if (accept2(x)) {
                level[x] = -1;
                selected.push_back(x);
                break;
            }
        }
    }
    if (selected.empty() || (int)selected.size() == n) return selected;
    vector<int> layers, head, outside, link(n);
    int min_level = 1;
    auto swap_layer_to_back = [&](int k) {
        int l = k ? layers[k - 1] : 0, r = layers[k];
        int size = (int)selected.size();
        int m = min(r - l, size - r);
        swap_ranges(selected.begin() + l, selected.begin() + l + m, selected.end() - m);
        return size - (r - l);
    };
    auto exchange = [&](auto& build, int v, int l) {
        int r = (int)selected.size(), keep = 0;
        while (r - l > 1) {
            int m = l + (r - l) / 2;
            if (build(m, keep)(v)) l = m;
            else r = m;
            keep = l;
        }
        return l;
    };

    while (true) {
        head.assign(selected.size() + 2, -1);
        for (int v = n - 1; v >= 0; --v) {
            if (level[v] < 0) continue;
            link[v] = head[level[v]];
            head[level[v]] = v;
        }
        int sink = -1;
        layers.assign(1, 0);
        for (int k = 0;; ++k) {
            outside.clear();
            auto accept1 = left(swap_layer_to_back(k));
            if (k < min_level) {
                for (int v = head[k], w; v >= 0; v = w) {
                    w = link[v];
                    if (!accept1(v)) {
                        ++level[v];
                        link[v] = head[k + 1];
                        head[k + 1] = v;
                    } else {
                        outside.push_back(v);
                    }
                }
            } else {
                auto accept2 = right((int)selected.size());
                for (int v = head[k], w; v >= 0; v = w) {
                    w = link[v];
                    if (!accept1(v)) {
                        ++level[v];
                        link[v] = head[k + 1];
                        head[k + 1] = v;
                    } else if (accept2(v)) {
                        sink = v;
                        break;
                    } else {
                        outside.push_back(v);
                    }
                }
            }
            swap_layer_to_back(k);
            if (sink != -1) break;
            int i = 0, r = layers[k];
            while (r < (int)selected.size() && i < (int)outside.size()) {
                auto can_add = right(r);
                while (i < (int)outside.size() && !can_add(outside[i])) ++i;
                if (i == (int)outside.size()) break;
                int v = outside[i];
                int j = exchange(right, v, r);
                swap(selected[r], selected[j]);
                link[selected[r]] = v;
                ++r;
            }
            if (r == layers[k]) {
                sort(selected.begin(), selected.end());
                return selected;
            }
            layers.push_back(r);
        }
        min_level = (int)layers.size() - 1;
        level[sink] = -1;
        for (int k = min_level; k > 0; --k) {
            int prefix = swap_layer_to_back(k);
            int u = selected[exchange(left, sink, prefix)];
            level[u] = k;
            sink = link[u];
            level[sink] = -1;
        }
        selected.clear();
        for (int v = 0; v < n; ++v) if (level[v] < 0) selected.push_back(v);
    }
}

#endif

/**
 * @brief マトロイドの最大共通独立集合
 */
