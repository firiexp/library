#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_SKEW_PERSISTENT_QUEUE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_SKEW_PERSISTENT_QUEUE_CPP

template<class T>
class SkewPersistentQueue {
    struct Node {
        int parent, jump, depth;
        int child = -1;
        T value;

        Node(int parent, int jump, int depth, const T &value)
            : parent(parent), jump(jump), depth(depth), value(value) {}
    };
    struct Version {
        int head, tail, second;
        Version(int head, int tail, int second = -1) : head(head), tail(tail), second(second) {}
    };
    vector<Node> nodes;
    vector<Version> versions;

    int depth(int v) const { return v < 0 ? 0 : nodes[v].depth; }

    int locate(int head, int tail, int k) const {
        if (k == 0) return head;
        int start = depth(head);
        if (tail - head == depth(tail) - start) return head + k;
        int v = tail, target = start + k;
        while (nodes[v].depth > target) {
            int u = nodes[v].jump;
            v = depth(u) >= target ? u : nodes[v].parent;
        }
        return v;
    }

public:
    explicit SkewPersistentQueue(int updates = 0) {
        assert(updates >= 0);
        nodes.reserve(updates);
        versions.reserve(size_t(updates) + 1);
        versions.emplace_back(-1, -1);
    }

    int push(int version, const T &value) {
        assert(0 <= version && version < int(versions.size()));
        auto [head, parent, second] = versions[version];
        int id = nodes.size(), jump = parent;
        int d = depth(parent);
        if (parent < 0) {
            head = id;
        } else {
            auto &p = nodes[parent];
            int next = p.jump;
            if (next >= 0 && d - depth(next) == depth(next) - depth(nodes[next].jump)) {
                jump = nodes[next].jump;
            }
        }
        nodes.emplace_back(parent, jump, d + 1, value);
        if (parent >= 0) {
            int &child = nodes[parent].child;
            child = child == -1 ? id : -2;
        }
        versions.emplace_back(head, id, head == parent ? id : second);
        return int(versions.size()) - 1;
    }

    int pop(int version) {
        assert(!empty(version));
        auto [head, tail, next] = versions[version];
        if (head == tail) {
            versions.emplace_back(-1, -1);
        } else {
            if (next < 0) next = nodes[head].child;
            if (next < 0) {
                next = locate(head, tail, 1);
                versions[version].second = next;
            }
            versions.emplace_back(next, tail);
        }
        return int(versions.size()) - 1;
    }

    T get(int version, int k) const {
        assert(0 <= k && k < size(version));
        const auto &s = versions[version];
        return nodes[locate(s.head, s.tail, k)].value;
    }

    T front(int version) const {
        assert(!empty(version));
        return nodes[versions[version].head].value;
    }

    T back(int version) const {
        assert(!empty(version));
        return nodes[versions[version].tail].value;
    }

    int size(int version) const {
        if (empty(version)) return 0;
        const auto &s = versions[version];
        return depth(s.tail) - depth(s.head) + 1;
    }

    bool empty(int version) const {
        assert(0 <= version && version < int(versions.size()));
        return versions[version].tail == -1;
    }
};

#endif

/**
 * @brief 線形領域の永続キュー (push, front 高速)
 */
