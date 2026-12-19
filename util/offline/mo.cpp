#ifndef FIRIEXP_LIBRARY_UTIL_OFFLINE_MO_CPP
#define FIRIEXP_LIBRARY_UTIL_OFFLINE_MO_CPP

struct Query {
    int l, r, no;
    Query(int l, int r, int no) : l(l), r(r), no(no) {}
    Query() : l(0), r(0), no(0) {}
    struct Order {
        int bucket_size;
        uint64_t key(const Query &q) const {
            assert(bucket_size > 0);
            uint32_t block = q.l / bucket_size, right = q.r;
            if (!(block & 1)) right = ~right;
            return (uint64_t(block) << 32) | right;
        }
        bool operator()(const Query &a, const Query &b) const {
            return key(a) < key(b);
        }
    };
    bool operator<(const Query &other) const {
        return Order{1}(*this, other);
    }
};

template<class AddLeft, class AddRight, class EraseLeft, class EraseRight, class Output>
void mo_solve(int n, const vector<Query>& queries, AddLeft add_left, AddRight add_right,
              EraseLeft erase_left, EraseRight erase_right, Output output, int bucket_size = 0) {
    assert(n >= 0);
    if (queries.empty()) return;
    if (bucket_size <= 0) bucket_size = max(1, (int)(n / sqrt((double)queries.size())));
    struct OrderedQuery {
        uint64_t key;
        size_t index;
    };
    vector<OrderedQuery> qs;
    qs.reserve(queries.size());
    Query::Order order{bucket_size};
    for (size_t i = 0; i < queries.size(); ++i) {
        const auto &q = queries[i];
        assert(0 <= q.l && q.l <= q.r && q.r <= n);
        qs.push_back({order.key(q), i});
    }
    sort(qs.begin(), qs.end(), [](const OrderedQuery& a, const OrderedQuery& b) {
        return a.key < b.key;
    });
    int l = 0, r = 0;
    for (const auto& ordered : qs) {
        const auto& q = queries[ordered.index];
        while (q.l < l) add_left(--l);
        while (r < q.r) add_right(r++);
        while (l < q.l) erase_left(l++);
        while (q.r < r) erase_right(--r);
        output(q.no);
    }
}

template<class Add, class Erase, class Output>
void mo_solve(int n, const vector<Query>& queries, Add add, Erase erase, Output output, int bucket_size = 0) {
    mo_solve<Add&, Add&, Erase&, Erase&, Output&>(
        n, queries, add, add, erase, erase, output, bucket_size);
}

#endif

/**
 * @brief Mo's Algorithm
 */
