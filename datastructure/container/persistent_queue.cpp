#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_PERSISTENT_QUEUE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_PERSISTENT_QUEUE_CPP

template<class T>
class PersistentQueue {
    struct Node {
        T value;
        int parent, table;
    };
    struct Version {
        int tail, length;
    };

    vector<Node> nodes;
    vector<vector<int>> rows;
    vector<Version> versions{{-1, 0}};

public:
    int push(int version, const T &value) {
        assert(0 <= version && version < (int)versions.size());
        auto state = versions[version];
        int length = state.length + 1;
        int table = -1;
        if (state.tail != -1) {
            int &phase = nodes[state.tail].table;
            if (phase > -7) {
                table = min(0, phase) - 1;
            } else {
                if (phase == -7) {
                    rows.emplace_back();
                    phase = -7 - (int)rows.size();
                }
                table = -8 - phase;
                auto &row = rows[table];
                if (length > 8 && row.empty()) {
                    int node = state.tail;
                    for (int i = 1; i < 8; ++i) node = nodes[node].parent;
                    row.push_back(node);
                }
                while ((8LL << row.size()) < length) {
                    int half = row.back();
                    row.push_back(rows[nodes[half].table][row.size() - 1]);
                }
            }
        }
        int id = (int)nodes.size();
        nodes.push_back({value, state.tail, table});
        versions.push_back({id, length});
        return (int)versions.size() - 1;
    }

    int pop(int version) {
        assert(!empty(version));
        auto state = versions[version];
        if (--state.length == 0) state.tail = -1;
        versions.push_back(state);
        return (int)versions.size() - 1;
    }

    T front(int version) const {
        return get(version, 0);
    }

    T get(int version, int k) const {
        int node = versions[version].tail;
        int distance = versions[version].length - 1 - k;
        while (distance && nodes[node].table < 0) {
            node = nodes[node].parent;
            --distance;
        }
        for (int bit = 0, blocks = distance / 8; blocks; ++bit, blocks >>= 1) {
            if (blocks & 1) node = rows[nodes[node].table][bit];
        }
        for (int i = 0; i < distance % 8; ++i) node = nodes[node].parent;
        return nodes[node].value;
    }

    T back(int version) const {
        return nodes[versions[version].tail].value;
    }

    int size(int version) const {
        assert(0 <= version && version < (int)versions.size());
        return versions[version].length;
    }

    bool empty(int version) const { return size(version) == 0; }
};

#endif

/**
 * @brief 永続キュー
 */
