---
title: 重み付きWavelet Matrix(Weighted Wavelet Matrix)
documentation_of: //datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp
---

## 説明
静的配列の区間内で、値の順位、指定した値域に含まれる要素数と重み和を求める。

## できること
配列長を $N$、異なる値の個数を $\sigma$ とする。

- `WeightedWaveletMatrix<T, U> wm(v, w)`
  値配列 `v` と重み配列 `w` から構築する。$O(N \log N)$
- `build_from_index(idx, sorted_vals, w)`
  圧縮済み index 列 `idx` と昇順の値列 `sorted_vals`、重み列 `w` から構築する。$O(N \log \sigma)$
- `bool prev_value(l, r, upper, res)`
  区間 $[l,r)$ にある `upper` 未満の最大値を `res` に返す。該当する値がなければ `res` を変更せず `false` を返す。$O(\log \sigma)$
- `bool next_value(l, r, lower, res)`
  区間 $[l,r)$ にある `lower` 以上の最小値を `res` に返す。該当する値がなければ `res` を変更せず `false` を返す。$O(\log \sigma)$
- `T kth_smallest(l, r, k)`, `T kth_largest(l, r, k)`
  区間 $[l, r)$ で小さい方、大きい方からそれぞれ `k` 番目の値を返す。順位は 0 始まりで、`0 <= k < r - l` とする。$O(\log \sigma)$
- `KthResult kth_smallest_with_sum(l, r, k)`
  区間 $[l, r)$ の要素を値の昇順（同値なら元の添字の昇順）に並べたとき、0 始まりで `k` 番目の値を `value`、先頭 `k + 1` 個の重み和を `sum` に返す。`0 <= k < r - l` とする。$O(\log \sigma)$
- `T weighted_kth(l, r, U k)`
  区間 $[l, r)$ の要素を値の昇順に並べ、累積重みが `k` を初めて超える値を返す。重みは非負かつ答えが存在する必要がある。$O(\log \sigma)$
- `U sum_k_smallest(l, r, k)`
  区間 $[l, r)$ の要素を値の昇順（同値なら元の添字の昇順）に並べたとき、先頭 `k` 個の重み和を返す。`0 <= k <= r - l` とし、`k == 0` なら和は 0。$O(\log \sigma)$
- `freq(l, r, x)`, `sum_equal(l, r, x)`, `count_sum_equal(l, r, x)`
  区間 $[l, r)$ で値が `x` の要素について、それぞれ個数、重み和、両方を返す。$O(\log \sigma)$
- `range_freq(l, r, lower, upper)`, `range_sum(l, r, lower, upper)`, `range_count_sum(l, r, lower, upper)`
  区間 $[l, r)$ で値が $\mathrm{lower} \le a_i < \mathrm{upper}$ の要素について、それぞれ個数、重み和、両方を返す。$O(\log \sigma)$
- `count_sum_less(l, r, x)`
  区間 $[l, r)$ のうち `x` 未満の要素数と重み和を返す。$O(\log \sigma)$
- `count_sum_less_equal(l, r, x)`
  区間 $[l, r)$ のうち `x` 以下の要素数と重み和を返す。$O(\log \sigma)$
- `count_sum_less_index(l, r, xi)`
  区間 $[l, r)$ のうち圧縮 index `xi` 未満の要素数と重み和を返す。$O(\log \sigma)$
- `count_less_index(l, r, xi)`
  区間 $[l, r)$ のうち圧縮 index `xi` 未満の要素数を返す。$O(\log \sigma)$
- `count_less(l, r, x)`
  区間 $[l, r)$ のうち `x` 未満の個数を返す。$O(\log \sigma)$
- `count_less_equal(l, r, x)`
  区間 $[l, r)$ のうち `x` 以下の個数を返す。$O(\log \sigma)$
- `sum_less(l, r, x)`
  区間 $[l, r)$ のうち `x` 未満の重み和を返す。$O(\log \sigma)$
- `sum_less_equal(l, r, x)`
  区間 $[l, r)$ のうち `x` 以下の重み和を返す。$O(\log \sigma)$
- `range_cursor(l, r)`
  区間 $[l, r)$ の読み取り専用 Cursor を返す。空区間も指定できる。$O(1)$
- `split(cur)`
  非葉 Cursor を値の小さい側 `low` と大きい側 `high` に分ける。$O(1)$
- `cur.count()`, `cur.sum()`, `cur.info()`
  要素数、重み和、両者を持つ `CountSum` を返す。$O(1)$
- `cur.empty()`, `cur.is_leaf()`
  空か、値が確定した葉かを返す。$O(1)$
- `cur.value()`
  空でない葉の値を返す。$O(1)$

## 使い方
`WeightedWaveletMatrix<T, U> wm(v, w);` で構築する。`v` と `w` は同じ長さにし、`T` は値の型、`U` は重みとその総和の型とする。
圧縮済みなら、重複のない昇順の値列 `sorted_vals` と各要素の添字列 `idx` で `build_from_index(idx, sorted_vals, w)` を呼ぶ。
要素数と重み和をまとめて返す API の返り値 `CountSum` は、`count` と `sum` を持つ。

## 例
```cpp
WeightedWaveletMatrix<int, long long> wm({3, 1, 3, 2}, {10, -2, 7, 5});
auto result = wm.kth_smallest_with_sum(0, 4, 2);
auto value = result.value;
auto sum = result.sum;
auto median = wm.weighted_kth(2, 4, 6); // 3
```

選ばれる要素の元の添字は `1, 3, 0` で、`value` は `3`、`sum` は `13` となる。

2 区間を合わせた `k` 番目（0-indexed）の値と、その値未満の重み和を求める。重なる位置は 2 回数える。

```cpp
auto a = wm.range_cursor(l1, r1);
auto b = wm.range_cursor(l2, r2);
assert(0 <= k && k < a.count() + b.count());
long long less_sum = 0;
while (!a.is_leaf()) {
    auto x = wm.split(a), y = wm.split(b);
    int low = x.low.count() + y.low.count();
    if (k < low) {
        a = x.low;
        b = y.low;
    } else {
        k -= low;
        less_sum += x.low.sum() + y.low.sum();
        a = x.high;
        b = y.high;
    }
}
auto kth = a.empty() ? b.value() : a.value();
```

## 実装上の補足
- 値は内部で座標圧縮して扱う。圧縮済み index 版の API は二分探索を省ける。
- Cursor は生成元の再構築・代入・move・破棄で無効になる。$K$ 区間を同時に辿ると $O(K \log \sigma)$。
