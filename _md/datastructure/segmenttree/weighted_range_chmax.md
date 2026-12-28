---
title: 区間 chmax と重み付き和の増分
documentation_of: //datastructure/segmenttree/weighted_range_chmax.cpp
---

## 説明
区間内の各値を指定した値以上に引き上げ、重み付き和がどれだけ増えたかを求める。

## できること
配列の長さを $N$、位置 $i$ の値を $a_i$、重みを $w_i$ とする。

- `WeightedRangeChmax seg(const vector<uint32_t>& weights)`
  重みを `weights`、すべての値を 0 として構築する。配列の長さと重みの総和はそれぞれ $2^{32}-1$ 以下とする。時間・領域 $O(N)$
- `uint64_t chmax(uint32_t l, uint32_t r, uint32_t x, uint32_t floor = 0)`
  区間 `[l, r)` の各値を $a_i \gets \max(a_i,x)$ とし、$\sum_{i=l}^{r-1} w_i \max(a_i,\mathrm{floor})$ の増分を返す。償却 $O(\log N)$

## 使い方
重み付き和そのものの増分を求めるときは `floor` を省略する。`floor` を指定すると、その値を超えた分だけを数える。更新する値には影響しない。

```cpp
WeightedRangeChmax seg({2, 3});
auto a = seg.chmax(0, 1, 4);    // 8
auto b = seg.chmax(0, 2, 6, 3); // 2 * (6 - 4) + 3 * (6 - 3) = 13
```

## 実装上の補足
16 分木の各節点に、最小値と、その値を取る要素の重みの合計を持つ。
区間全体を更新するとき、最小値だけが変わるなら、この合計に値の差を掛けて増分を求める。
AVX-512F が使える環境では 16 個の子をまとめて判定する。

区間加算や区間 chmin も必要な場合は [Segment Tree Beats](segbeats.cpp.html) を使う。
