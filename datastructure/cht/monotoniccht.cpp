#ifndef FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_MONOTONICCHT_CPP
#define FIRIEXP_LIBRARY_DATASTRUCTURE_CHT_MONOTONICCHT_CPP

template<class T, bool get_max = false>
class MonotonicCHT {
    struct P {
        T first, second;
        int id = -1;
    };
    int next_id = 0;
    deque<P> lines;
public:
    MonotonicCHT() = default;
    bool empty() const { return lines.empty(); }
    size_t size() const { return lines.size(); }
    void clear() { lines.clear(); next_id = 0; }

    bool check(P l1, P l2, P l3){
        if constexpr (is_integral_v<T>) {
            return (((__int128)l2.second - l1.second) * ((__int128)l2.first - l3.first)
                 >= ((__int128)l3.second - l2.second) * ((__int128)l1.first - l2.first));
        } else {
            return ((static_cast<long double>(l2.second) - l1.second) * (static_cast<long double>(l2.first) - l3.first)
                 >= (static_cast<long double>(l3.second) - l2.second) * (static_cast<long double>(l1.first) - l2.first));
        }
    }

    int add_line(T a, T b, int id = -1) {
        if (id == -1) id = next_id;
        assert(id >= 0);
        ++next_id;
        if(get_max) a = -a, b = -b;
        P L{a, b, id};
        if(lines.empty()){
            lines.emplace_back(L);
            return id;
        }
        if(lines.front().first <= a){
            if(lines.front().first == a){
                if(lines.front().second <= b) return id;
                else lines.pop_front();
            }
            while(lines.size() >= 2 && check(L, lines.front(), lines[1])) lines.pop_front();
            lines.emplace_front(L);
        }else {
            if(lines.back().first == a){
                if(lines.back().second <= b) return id;
                else lines.pop_back();
            }
            while(lines.size() >= 2 && check(lines[lines.size()-2], lines.back(), L)) lines.pop_back();
            lines.emplace_back(L);
        }
        return id;
    }

    T val(const P &L, const T &x) const { return L.first * x + L.second; }
private:
    pair<T, int> result(const P &line, T x) const {
        return {get_max ? -val(line, x) : val(line, x), line.id};
    }

public:
    pair<T, int> query_with_id(T x) const {
        if (lines.empty()) return {get_max ? -INF<T> : INF<T>, -1};
        int l = -1, r = lines.size() - 1;
        while(r - l > 1){
            int mid = (l+r) >> 1;
            if(val(lines[mid], x) >= val(lines[mid+1], x)) l = mid;
            else r = mid;
        }
        return result(lines[r], x);
    }

    pair<T, int> query_increase_with_id(T x){
        if (lines.empty()) return {get_max ? -INF<T> : INF<T>, -1};
        while(lines.size() >= 2 && val(lines.front(), x) >= val(lines[1], x)) lines.pop_front();
        return result(lines.front(), x);
    }

    pair<T, int> query_decrease_with_id(T x){
        if (lines.empty()) return {get_max ? -INF<T> : INF<T>, -1};
        while(lines.size() >= 2 && val(lines.back(), x) >= val(lines[lines.size() - 2], x)) lines.pop_back();
        return result(lines.back(), x);
    }

    T query(T x) const { return query_with_id(x).first; }
    T query_increase(T x) { return query_increase_with_id(x).first; }
    T query_decrease(T x) { return query_decrease_with_id(x).first; }
};

#endif

/**
 * @brief CHT (傾きが単調な直線集合)
 */
