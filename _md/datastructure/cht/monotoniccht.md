---
title: CHT (傾きが単調な直線集合)
documentation_of: //datastructure/cht/monotoniccht.cpp
---

## 説明
傾きが単調な順に直線を追加し、指定した座標での最小値または最大値と、その値を取る直線の ID を求める。
クエリの座標も単調なら、不要になった直線を削除しながら償却 $O(1)$ で答えられる。

## できること
`T` は傾き、切片、クエリの座標、返す値の型。`get_max = false`（既定値）で最小値、`true` で最大値を求める。
追加した直線の総数を $N$ とする。使用領域は $O(N)$。

- `MonotonicCHT<T, get_max> cht`
  空の集合を作る。$O(1)$
- `int add_line(T a, T b, int id = -1)`
  直線 $y=ax+b$ を追加し、ID を返す。傾きは広義単調増加または広義単調減少の順に渡す。償却 $O(1)$
- `T query(T x) const`
  $x$ での最適値を返す。直線がなければ `INF<T>`（最大値版は `-INF<T>`）を返す。$O(\log N)$
- `pair<T, int> query_with_id(T x) const`
  `query(x)` の返り値と直線の ID を組にして返す。同値なら最適な直線のうち 1 本を選ぶ。直線がなければ ID は `-1`。$O(\log N)$
- `T query_increase(T x)` / `T query_decrease(T x)`
  `query(x)` と同じ値を返す。座標が広義単調増加なら `query_increase`、広義単調減少なら `query_decrease` を使う。償却 $O(1)$
- `pair<T, int> query_increase_with_id(T x)` / `pair<T, int> query_decrease_with_id(T x)`
  `query_with_id(x)` と同じ形式で返す。座標の順序はそれぞれ `query_increase`、`query_decrease` と同じ。償却 $O(1)$
- `bool empty() const`
  集合が空なら `true` を返す。$O(1)$
- `size_t size() const`
  保持している直線の本数を返す。$O(1)$
- `void clear()`
  集合を空にし、通し番号を 0 に戻す。確保した領域は再利用する。$O(1)$

## 使い方
単調クエリは不要な直線を削除するため、途中で座標の進む向きを変えない。
`id` は非負とする。省略すると、追加順に 0 始まりの通し番号を割り当てる（`id` を指定した追加も数える）。
`clear()` までの追加回数は `int` に収まる必要がある。

```cpp
MonotonicCHT<long long, true> cht;
cht.add_line(1, 2, 5);
cht.add_line(3, 0, 7);
auto best = cht.query_increase_with_id(2);  // {6, 7}
```

整数には 64 ビット以下の型を使い、傾きと切片は $|a|, |b| \le 2^{62}$ とする。
最適値が `T` に収まる必要がある。途中の積 $ax$ や最適でない直線の値は `T` の範囲を超えてもよい。
他の手法との使い分けは[CHT・凸最適化の選び方](../../guides/convex_optimization_guide.html)を参照。

## 実装上の補足
直線を追加順にブロックに分ける。任意順のクエリではブロックとその中の直線を順に二分探索する。
整数版はブロックの境界で最適な直線が切り替わる座標を記録する。
`__int128` が使えない場合は整数の積を上位と下位に分けて比較する。
浮動小数点数では不要な直線の判定に `long double` を使う。
