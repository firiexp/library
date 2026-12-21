---
title: マトロイドの最大共通独立集合
documentation_of: //graph/matching/matroid_intersection.cpp
---

## 説明
同じ台集合上の 2 つのマトロイドに対し、要素数が最大の共通独立集合を求める。

## できること
台集合の要素数を $N$、最大共通独立集合の大きさを $R$ とする。

- `vector<int> matroid_intersection(int n, Independent1&& independent1, Independent2&& independent2)`
  要素 `0` から `n - 1` までの最大共通独立集合を 1 つ選び、要素番号を昇順で返す。
  独立性判定は合計 $O(NR+R^2\log R)$ 回、関数本体の追加領域は $O(N)$。

## 使い方
各マトロイドの独立性を判定する関数を 1 つずつ渡す。関数オブジェクトはコピーせずに呼び出す。次の 2 形式を組み合わせてもよい。

- `independent(ids)` は要素番号の列を `const vector<int>&` で受け取り、その集合が独立なら `true` を返す。要素の順序に依存しない判定を用意する。
- `prepare(first, last)` は独立集合 $S$ の要素番号を `vector<int>::const_iterator` の半開区間 `[first, last)` で受け取り、関数 `can_add` を返す。`can_add(v)` は $v\notin S$ に対し $S\cup\{v\}$ が独立なら `true` を返す。複数の候補を同じ $S$ で判定するので、判定後も $S$ を保つ。

`prepare` の呼び出しは合計 $O(R^2\log R)$ 回で、同じ集合に対する複数の判定で準備結果を共有する。
渡した関数の実行時間を除くと、両方を `prepare` で渡す場合は $O(NR+R^2\log R)$ 時間、`independent` を使う場合は判定用の列を作る時間も含めて $O(NR+R^3)$ 時間。
$R=0$ のときはどちらの形式でも判定は $O(N)$ 回、準備は $O(1)$ 回、本体の処理は $O(N)$ 時間。

## 例
### 二部マッチング
二部グラフの辺を要素とし、左右それぞれで同じ頂点を使う辺を高々 1 本に制限する。右側では使用済みの頂点を記録し、各候補を $O(1)$ 時間で判定する。

```cpp
vector<int> left{0, 0, 1}, right{0, 1, 0};
auto independent = [&](const vector<int>& ids) {
    vector<bool> used(2);
    for (int id : ids) {
        if (used[left[id]]) return false;
        used[left[id]] = true;
    }
    return true;
};
auto prepare = [&](auto first, auto last) {
    vector<bool> used(2);
    for (; first != last; ++first) used[right[*first]] = true;
    return [&, used = move(used)](int id) { return !used[right[id]]; };
};
auto matching = matroid_intersection(3, independent, prepare);  // {1, 2}
```

### 虹色全域木
無向グラフの辺を要素とし、一方の関数で選んだ辺の色がすべて異なるかを、もう一方で選んだ辺が森をなすかを判定する。
頂点数を $V$ とすると、返された辺が $V-1$ 本なら、その辺集合が虹色全域木になる。

## 実装上の補足
貪欲法で極大な共通独立集合を作り、交換グラフの最短増加路に沿って更新する。幅優先探索では始点からの距離の下限を次の探索に引き継ぐ。

$S$ に $v$ を加えると従属になるとき、$S$ の一部を除いて $v$ を加えた集合が独立なら、除いた要素の中に $v$ と交換できるものがある。除いた要素を順に戻すと初めて従属になる位置が交換先の 1 つなので、二分探索で求められる。

距離の単調性と交換先の探索は [Faster Matroid Intersection](https://arxiv.org/abs/1911.10765) の補題 9、11 と第 5 節を参照。
