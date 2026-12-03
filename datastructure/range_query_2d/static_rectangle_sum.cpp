using std::min;
using std::vector;

#include "../segmenttree/binaryindexedtree.cpp"

template<class T, class Coord = int>
struct StaticRectangleSum {
    struct Point {
        Coord x, y;
        T w;
    };

    struct Event {
        Coord x, d, u;
        int id, sign;

        bool operator<(const Event& other) const {
            return x < other.x;
        }
    };

    vector<Point> points;
    vector<Event> events;

    void add_point(Coord x, Coord y, T w) {
        points.push_back({x, y, w});
    }

    void add_query(Coord l, Coord d, Coord r, Coord u) {
        int id = (int)events.size() / 2;
        events.push_back({r, d, u, id, 1});
        events.push_back({l, d, u, id, -1});
    }

    vector<T> solve() const {
        vector<Coord> ord_y;
        ord_y.reserve(points.size());
        for (const auto& p : points) ord_y.push_back(p.y);
        std::sort(ord_y.begin(), ord_y.end());
        ord_y.erase(std::unique(ord_y.begin(), ord_y.end()), ord_y.end());

        auto get_y = [&](Coord y) {
            return (int)(std::lower_bound(ord_y.begin(), ord_y.end(), y) - ord_y.begin());
        };

        struct RankedPoint {
            Coord x;
            int y;
            T w;
        };
        struct RankedEvent {
            Coord x;
            int d, u, id, sign;
        };
        vector<RankedPoint> ps;
        ps.reserve(points.size());
        for (const auto& p : points) ps.push_back({p.x, get_y(p.y), p.w});
        vector<RankedEvent> es;
        es.reserve(events.size());
        for (const auto& e : events) es.push_back({e.x, get_y(e.d), get_y(e.u), e.id, e.sign});

        auto by_x = [](const auto& a, const auto& b) { return a.x < b.x; };
        std::sort(ps.begin(), ps.end(), by_x);
        std::sort(es.begin(), es.end(), by_x);

        int q = (int)events.size() / 2;
        vector<T> ans(q, 0);
        BIT<T> bit((int)ord_y.size());
        int i = 0;
        for (auto e : es) {
            while (i < (int)ps.size() && ps[i].x < e.x) {
                bit.add(ps[i].y, ps[i].w);
                ++i;
            }
            T lower = bit.sum(e.d), upper = bit.sum(e.u);
            ans[e.id] += e.sign == 1 ? upper - lower : lower - upper;
        }
        return ans;
    }
};

/**
 * @brief 静的長方形和(Static Rectangle Sum)
 */
