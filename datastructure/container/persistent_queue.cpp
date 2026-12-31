#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_PERSISTENT_QUEUE_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CONTAINER_PERSISTENT_QUEUE_CPP

template<class T>
class PersistentQueue {
    static constexpr int stride = 8;

    struct Node {
        T value;
        int link;
    };
    struct Version {
        int tail, length;
    };

    template<class V>
    struct Blocks {
        static constexpr size_t width = max<size_t>(1, 32768 / sizeof(V));
        vector<vector<V>> blocks;
        size_t count = 0;

        size_t size() const { return count; }
        V &operator[](size_t i) { return blocks[i / width][i % width]; }
        const V &operator[](size_t i) const { return blocks[i / width][i % width]; }

        void push_back(V value) {
            if (count % width == 0) {
                if (is_nothrow_move_constructible_v<V> || blocks.size() == count / width) blocks.emplace_back();
                blocks.back().reserve(width);
            }
            blocks.back().push_back(std::move(value));
            ++count;
        }
    };

    Blocks<Node> nodes;
    vector<int> jumps;
    vector<unsigned char> phases;
    Blocks<Version> versions;

    int make_row(int u, int levels) {
        auto &link = nodes[u].link;
        if (link < 0) return ~link;
        if (jumps.size() > size_t(numeric_limits<int>::max() - stride - levels))
            throw length_error("PersistentQueue::push");
        int start = int(jumps.size());
        jumps.resize(start + stride + levels);
        for (int i = 0; i < stride; ++i) {
            jumps[start + i] = u;
            u = nodes[u].link;
        }
        for (int bit = 0; bit < levels; ++bit) {
            int step = stride << bit;
            jumps[start + stride + bit] = u;
            if (bit + 1 == levels) break;
            u = u < 0 ? u + step : jumps[u + stride + bit];
        }
        link = ~start;
        return start;
    }

public:
    PersistentQueue() { versions.push_back({-1, 0}); }

    int push(int version, const T &value) {
        assert(0 <= version && size_t(version) < versions.size());
        assert(versions.size() <= size_t(numeric_limits<int>::max()));
        auto [tail, length] = versions[version];
        int phase = tail < 0 ? 0 : phases[tail];
        int id = int(nodes.size());
        if (!phase) {
            if (tail >= 0 && tail + 1 != id) {
                tail = ~tail;
                phase = 1;
            }
        } else if (phase >= stride) {
            tail = make_row(tail, phase - stride);
            phase = 1;
        } else if (++phase == stride) {
            for (int x = length / stride; x; x >>= 1) ++phase;
        }
        nodes.push_back({value, tail});
        phases.push_back(phase);
        versions.push_back({id, length + 1});
        return int(versions.size() - 1);
    }

    int pop(int version) {
        assert(!empty(version));
        assert(versions.size() <= size_t(numeric_limits<int>::max()));
        auto state = versions[version];
        if (--state.length == 0) state.tail = -1;
        versions.push_back(state);
        return int(versions.size() - 1);
    }

    T get(int version, int k) const {
        assert(0 <= k && k < size(version));
        auto [u, length] = versions[version];
        int phase = phases[u];
        int d = length - 1 - k;
        if (!d) return nodes[u].value;
        if (!phase) return nodes[u - d].value;
        if (phase >= stride && nodes[u].link < 0) {
            u = ~nodes[u].link;
        } else {
            int count = min(phase, stride);
            while (d && count) {
                u = nodes[u].link;
                --d;
                --count;
            }
            if (count) return nodes[u].value;
        }
        for (int bit = 0; u >= 0 && d >= stride; ++bit) {
            if (!(d & (stride << bit))) continue;
            u = jumps[u + stride + bit];
            d -= stride << bit;
        }
        return nodes[u < 0 ? ~u - d : jumps[u + d]].value;
    }

    T front(int version) const { return get(version, 0); }

    T back(int version) const {
        assert(!empty(version));
        return nodes[versions[version].tail].value;
    }

    int size(int version) const {
        assert(0 <= version && size_t(version) < versions.size());
        return versions[version].length;
    }

    bool empty(int version) const { return size(version) == 0; }
};

#endif

/**
 * @brief 永続キュー
 */
