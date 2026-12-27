---
title: 一般グラフ最大マッチング(General Matching)
documentation_of: //graph/matching/general_matching.cpp
---

## 説明
自己ループ・多重辺のない無向グラフで、頂点を共有しない辺を最大何本選べるか求める。
選んだ辺の一覧も取得できる。

## できること
頂点数を $N$、辺数を $M$ とし、$\alpha$ は逆 Ackermann 関数を表す。

- `GeneralMatching gm(n)`
  頂点数 `n` のグラフを作る。$O(N)$
- `void add_edge(int u, int v)`
  無向辺 `u - v` を追加する。償却 $O(1)$
- `int max_matching()`
  最大マッチングの辺数を返す。$O(N+NM\alpha(N))$
- `const vector<int>& get_match() const`
  各頂点の相手を持つ配列を参照する。未マッチの頂点の要素は `-1`。$O(1)$
- `vector<pair<int, int>> get_pairs() const`
  マッチした各辺を `u < v` の組 `(u, v)` で返す。$O(N)$

## 使い方
辺を追加してから `max_matching()` を 1 回呼ぶ。
最大マッチングが複数あるときは、そのうちの 1 つを `get_pairs()` で取得できる。

```cpp
GeneralMatching gm(4);
gm.add_edge(0, 1);
gm.add_edge(1, 2);
gm.add_edge(2, 0);
gm.add_edge(2, 3);
int matched = gm.max_matching();  // 2
auto pairs = gm.get_pairs();      // { {0, 1}, {2, 3} }
```

## 実装上の補足
未マッチの頂点同士を貪欲に結んでから、Edmonds の blossom アルゴリズムで増加路を探す。
辺数が $\lfloor N/2\rfloor$ に達するか、増加路がなくなると探索を終える。
奇閉路を縮約するときは、交互木の 2 頂点から共通祖先までの経路を Union-Find でまとめる。
増加路を復元するときは、縮約に使った辺をたどって奇閉路を展開する。空間計算量は $O(N+M)$。
