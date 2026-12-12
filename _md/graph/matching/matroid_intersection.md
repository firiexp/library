---
title: マトロイドの最大共通独立集合
documentation_of: //graph/matching/matroid_intersection.cpp
---

## 説明
同じ台集合上の2つのマトロイドに対し、要素数が最大の共通独立集合を求める。

## できること
台集合の要素数を $N$、最大共通独立集合の大きさを $R$ とする。

- `vector<int> matroid_intersection(int n, Independent1 independent1, Independent2 independent2)`
  要素 `0` から `n - 1` を台集合とする最大共通独立集合を求め、その要素番号を昇順で返す。
  独立性判定の呼び出し回数と計算量（判定を除く）は最悪 $O(NR^2)$、追加領域は $O(N)$。

## 使い方
各マトロイドの独立性を判定する関数を1つずつ用意し、台集合の要素数 `n` とともに `matroid_intersection(n, independent1, independent2)` に渡す。
各関数は要素番号の列を `const vector<int>&` で受け取り、列の順序にかかわらず、その集合が独立なら `true` を返す。

## 例
### 二部マッチング
二部グラフの辺を要素とし、左右それぞれで同じ頂点を使う辺を高々1本に制限する。

```cpp
vector<int> left{0, 0, 1}, right{0, 1, 0};
auto independent = [](const vector<int> &ids, const vector<int> &endpoint) {
    vector<bool> used(2);
    for (int id : ids) {
        int v = endpoint[id];
        if (used[v]) return false;
        used[v] = true;
    }
    return true;
};
auto matching = matroid_intersection(3,
    [&](const vector<int> &ids) { return independent(ids, left); },
    [&](const vector<int> &ids) { return independent(ids, right); });
// matching == vector<int>{1, 2}
```

### 虹色全域木
無向グラフの辺を要素とし、一方の関数で選んだ辺の色がすべて異なるかを、もう一方で選んだ辺が森をなすかを判定する。
頂点数を $V$ とすると、返された辺が $V-1$ 本なら、その辺集合が虹色全域木になる。

## 実装上の補足
交換グラフ上で幅優先探索し、最短の増加路に沿って要素を入れ替える。
