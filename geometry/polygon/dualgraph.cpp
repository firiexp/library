#ifndef FIRIEXP_LIBRARY_GEOMETRY_POLYGON_DUALGRAPH_CPP
#define FIRIEXP_LIBRARY_GEOMETRY_POLYGON_DUALGRAPH_CPP

#include "../basic/geometry.cpp"

class DualGraph {
    struct P {
        int to, nxt, id, id2, rev;
        P(int to = 0, int nxt = 0, int id = 0, int rev = 0) : to(to), nxt(nxt), id(id), rev(rev), id2(0) {};
        bool operator!=(P x){ return to != x.to || nxt != x.nxt || id != x.id || rev != x.rev; }
    };
public:
    int n, m;
    Polygon v;
    vector<vector<P>> G_;
    vector<vector<int>> G;
    vector<vector<Point>> A;
    DualGraph(Polygon v) : v(v), n(v.size()), G_(n), m(0) {}

    void add_point(Point P){ v.emplace_back(P); n++; G_.emplace_back(); }
    void add_edge(int a, int b){
        G_[a].emplace_back(b, 0, m, 0);
        G_[b].emplace_back(a, 0, m++, 0);
    }

    void build(){
        vector<int> l(m), r(m);
        vector<double> angles;
        for (int i = 0; i < n; ++i) {
            if (G_[i].size() >= 16) {
                angles.resize(G_[i].size());
                for (int j = 0; j < (int)G_[i].size(); ++j) {
                    angles[j] = arg(v[G_[i][j].to] - v[i]);
                    G_[i][j].id2 = j;
                }
                sort(G_[i].begin(), G_[i].end(), [&](const P &a, const P &b){ return angles[a.id2] < angles[b.id2]; });
            } else {
                sort(G_[i].begin(), G_[i].end(), [&](const P &a, const P &b){ return arg(v[a.to]-v[i]) < arg(v[b.to]-v[i]); });
            }
            for (int j = 0; j < G_[i].size(); ++j) {
                G_[i][j].nxt = (j + 1) % G_[i].size();
                G_[i][j].id2 = 0;
                if(i < G_[i][j].to) l[G_[i][j].id] = j;
                else r[G_[i][j].id] = j;
            }
        }
        for (int i = 0; i < n; ++i) {
            for (auto &&e : G_[i]) {
                e.rev = (i < e.to ? r[e.id] : l[e.id]);
            }
        }
        int cur = 1;
        A = move(vector<vector<Point>>());
        for (int i = 0; i < n; ++i) {
            for (auto &&x : G_[i]) {
                if(x.id2) continue;
                A.emplace_back();
                int from = i;
                auto e = &x;
                do {
                    A.back().emplace_back(v[from]);
                    e->id2 = cur;
                    from = e->to;
                    e = &G_[from][G_[from][e->rev].nxt];
                } while(e != &x);
                cur++;
            }
        }
        for (int i = 0; i < n; ++i) {
            for (auto &&e : G_[i]) {
                (i < e.to ? l[e.id] : r[e.id]) = e.id2-1;
            }
        }
        G = move(vector<vector<int>>(A.size()));
        for (int i = 0; i < m; ++i) {
            G[l[i]].emplace_back(r[i]);
            G[r[i]].emplace_back(l[i]);
        }
    }
};

#endif

/**
 * @brief 双対グラフ(Dual Graph)
 */
