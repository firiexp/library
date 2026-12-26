#ifndef FIRIEXP_LIBRARY_DP_BOUNDED_KNAPSACK_CPP
#define FIRIEXP_LIBRARY_DP_BOUNDED_KNAPSACK_CPP

struct BoundedKnapsackItem {
    int weight;
    long long value, count;
};

inline vector<long long> bounded_knapsack(const vector<BoundedKnapsackItem>& items, int capacity) {
    const long long unreachable = -INF<ll>;
    vector<long long> dp(capacity + 1, unreachable);
    unique_ptr<long long[]> values;
    unique_ptr<int[]> indices;
    dp[0] = 0;
    int reach = 0, stride = 0;
    for (auto [weight, value, count] : items) {
        if (count == 0 || weight > capacity) continue;
        if (stride != 1 && stride != weight) stride = std::gcd(stride, weight);
        int limit = capacity / weight;
        if (count >= limit || reach == 0) {
            reach = reach == 0 ? weight * (int)min<long long>(count, limit) : capacity;
            if (stride == weight) {
                long long best = 0;
                for (long long w = weight; w <= reach; w += weight) {
                    best = max(dp[w], best + value);
                    dp[w] = best;
                }
            } else {
                for (long long w = weight; w <= capacity; w += stride) {
                    if (dp[w - weight] != unreachable)
                        dp[w] = max(dp[w], dp[w - weight] + value);
                }
            }
            continue;
        }
        int copies = (int)count;
        if (copies <= 32) {
            for (int step = 1; copies > 0; step <<= 1) {
                int take = min(step, copies);
                int total_weight = take * weight;
                long long total_value = take * value;
                if (reach < capacity) reach = min(reach, capacity - total_weight) + total_weight;
                if (stride > 1) reach -= reach % stride;
                for (int w = reach; w >= total_weight; w -= stride) {
                    if (dp[w - total_weight] != unreachable)
                        dp[w] = max(dp[w], dp[w - total_weight] + total_value);
                }
                copies -= take;
            }
        } else {
            if (!indices) {
                indices.reset(new int[capacity + 1]);
                values.reset(new long long[capacity + 1]);
            }
            int residues = min(weight, reach + 1);
            reach = min(reach, capacity - copies * weight) + copies * weight;
            for (int r = 0; r < residues; r += stride) {
                int head = 0, tail = 0;
                for (int j = 0; j <= (reach - r) / weight; ++j) {
                    int w = r + j * weight;
                    long long offset = j * value;
                    while (head < tail && indices[head] < j - copies) ++head;
                    if (dp[w] != unreachable) {
                        long long candidate = dp[w] - offset;
                        while (head < tail && values[tail - 1] <= candidate) --tail;
                        indices[tail] = j;
                        values[tail++] = candidate;
                    }
                    dp[w] = head < tail ? values[head] + offset : unreachable;
                }
            }
        }
    }
    return dp;
}

#endif

/**
 * @brief 個数制限付きナップサック
 */
