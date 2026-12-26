#ifndef FIRIEXP_LIBRARY_STRING_AUTOMATON_DFA_MINIMIZE_CPP
#define FIRIEXP_LIBRARY_STRING_AUTOMATON_DFA_MINIMIZE_CPP

#include "../internal/dfa_table.cpp"

template<int W>
DFA<W> minimize(const DFA<W>& a) {
    if (a.initial == -1) return {};
    vector<int> index(a.next.size(), -1), states{a.initial};
    int accepted = 0;
    size_t missing = 0;
    index[a.initial] = 0;
    for (size_t i = 0; i < states.size(); ++i) {
        accepted += bool(a.accept[states[i]]);
        for (int to : a.next[states[i]]) {
            if (to == -1) {
                ++missing;
                continue;
            }
            if (index[to] == -1) {
                index[to] = states.size();
                states.push_back(to);
            }
        }
    }
    if (!accepted) return {};
    assert(states.size() < numeric_limits<int>::max());
    int reachable = states.size();
    bool dense = missing <= size_t(W) * reachable / 2;
    int n = reachable + int(dense);
    vector<int> order(n), group(n), position(n);
    int front = 0, back = accepted;
    for (int v = 0; v < n; ++v) {
        group[v] = v == reachable || !a.accept[states[v]];
        position[v] = group[v] ? back++ : front++;
        order[position[v]] = v;
    }
    vector<size_t> offset;
    vector<pair<int, int>> incoming;
    vector<array<int, W>> head, link;
    if (dense) {
        head.resize(n);
        link.resize(n);
        for (auto& row : head) row.fill(-1);
        for (int v = 0; v < n; ++v) {
            for (int c = 0; c < W; ++c) {
                int to = v == reachable ? -1 : a.next[states[v]][c];
                to = to == -1 ? reachable : index[to];
                link[v][c] = head[to][c];
                head[to][c] = v;
            }
        }
    } else {
        offset.resize(n + 1);
        for (int v : states) {
            for (int to : a.next[v]) if (to != -1) ++offset[index[to]];
        }
        for (int v = 1; v <= n; ++v) offset[v] += offset[v - 1];
        incoming.resize(offset[n]);
        for (int v = 0; v < n; ++v) {
            for (int c = 0; c < W; ++c) {
                int to = a.next[states[v]][c];
                if (to != -1) incoming[--offset[index[to]]] = {v, c};
            }
        }
    }
    struct Block {
        int l, r, cut = l;
    };
    int implicit = dense ? -1 : 1;
    vector<Block> blocks{{0, accepted}, {accepted, n}};
    vector<int> pending{int(dense && accepted > n - accepted)}, touched, letters;
    vector<vector<int>> pred(dense ? 0 : W);
    vector<int> splitter;
    while (!pending.empty() && blocks.size() <= size_t(reachable)) {
        auto block = blocks[pending.back()];
        pending.pop_back();
        auto mark = [&](int v) {
            int id = group[v];
            auto& b = blocks[id];
            if (id != implicit && b.r - b.l == 1) return;
            if (b.cut == b.l) touched.push_back(id);
            int i = position[v], j = b.cut++;
            position[order[j]] = i;
            position[v] = j;
            swap(order[i], order[j]);
        };
        auto refine = [&] {
            for (int id : touched) {
                auto& b = blocks[id];
                int l = b.l, r = b.r, mid = b.cut;
                b.cut = l;
                if (id != implicit && mid == r) continue;
                if (id == implicit || mid - l <= r - mid) {
                    b.l = b.cut = mid;
                    r = mid;
                } else {
                    b.r = mid;
                    l = mid;
                }
                int next = blocks.size();
                blocks.push_back({l, r});
                for (int i = l; i < r; ++i) group[order[i]] = next;
                pending.push_back(next);
            }
            touched.clear();
        };
        if (dense) {
            splitter.assign(order.begin() + block.l, order.begin() + block.r);
            for (int c = 0; c < W; ++c) {
                for (int to : splitter) {
                    for (int v = head[to][c]; v != -1; v = link[v][c]) mark(v);
                }
                refine();
                if (blocks.size() == size_t(n)) break;
            }
        } else {
            for (int i = block.l; i < block.r; ++i) {
                int to = order[i];
                for (size_t j = offset[to]; j < offset[to + 1]; ++j) {
                    auto [v, c] = incoming[j];
                    if (pred[c].empty()) letters.push_back(c);
                    pred[c].push_back(v);
                }
            }
            for (int c : letters) {
                for (int v : pred[c]) mark(v);
                refine();
                pred[c].clear();
            }
            letters.clear();
        }
    }
    int dead = dense ? group[reachable] : 1;
    DFA<W> result;
    result.initial = 0;
    result.next.resize(blocks.size() - 1);
    result.accept.resize(result.next.size());
    vector<int> id(blocks.size(), -1);
    int count = 0;
    for (int v = 0; v < reachable; ++v) {
        if (group[v] != dead && id[group[v]] == -1) {
            id[group[v]] = count;
            order[count++] = states[v];
        }
    }
    for (int i = 0; i < count; ++i) {
        int v = order[i];
        for (int c = 0; c < W; ++c) {
            int to = a.next[v][c];
            result.next[i][c] = to == -1 ? -1 : id[group[index[to]]];
        }
        result.accept[i] = bool(a.accept[v]);
    }
    return result;
}

#endif

/**
 * @brief 有限オートマトンの最小化
 */
