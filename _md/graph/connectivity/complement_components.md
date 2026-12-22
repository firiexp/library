---
title: 補グラフの連結成分
documentation_of: //graph/connectivity/complement_components.cpp
---

## 説明
単純無向グラフの補グラフについて、連結成分を列挙する。
補グラフの隣接リストを作らずに求める。

## できること
元グラフの頂点数を $N$、辺数を $M$ とする。どちらの関数も $N=0$ なら空の配列を返す。作業領域に入力と出力は含めない。

- `vector<vector<int>> complement_components(const vector<vector<int>>& g)`
  隣接リストから補グラフの各連結成分を頂点列として返す。時間 $O(N+M)$、作業領域 $O(N)$
- `vector<vector<int>> complement_components(int n, const vector<pair<int, int>>& edges)`
  頂点数と辺列から補グラフの各連結成分を頂点列として返す。時間 $O(N+M)$、作業領域は $O(N)$ に加えて $O((M/N)^2)$ ビット

隣接リストの場合、元のグラフで次数が $N-1$ の頂点をすべて除く。残ったグラフの頂点数を $R$、最小次数を $\delta$、最大次数を $\Delta$ とすると、$R=0$ または $\delta+\Delta<R$ なら時間 $O(N)$。

## 使い方
頂点番号は `0` から `n-1` とし、自己ループ・平行辺を含めない。
隣接リスト `g` には両向きを登録する。辺列 `edges` には各無向辺を 1 回だけ入れる。

```cpp
vector<vector<int>> g(n);
g[u].push_back(v);
g[v].push_back(u);
auto components = complement_components(g);

vector<pair<int, int>> edges = { {u, v} };
auto groups = complement_components(n, edges);
```

各頂点は結果に 1 回ずつ現れる。
成分の順序と、成分内の頂点の順序は保証しない。

## 実装上の補足
未訪問の頂点を配列にまとめて幅優先探索する。
辺列を渡すと、隣接行列をビット列で持つ。$4M<N^2$ なら元グラフの最小次数を $d$ として、次数が $N-d$ 以上 $N-1$ 未満の頂点間の辺だけを記録する。
