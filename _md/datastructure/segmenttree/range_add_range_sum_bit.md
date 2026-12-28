---
title: 一次関数加算・区間和BIT
documentation_of: //datastructure/segmenttree/range_add_range_sum_bit.cpp
---

## 説明
区間内の各添字 $i$ の要素に $ai+b$ を加え、任意の区間の和を求める。定数加算と等差数列の加算の両方に使える。

## できること
配列長 $N$ は `int` に収まる非負整数とする。$0 \le k<N$、$0 \le l \le r \le N$ とする。
要素型 `T` は `T(0)`、加減算、`+=`、`long long` との積を扱える型とする。
整数型では、初期値の差分、係数と添字や添字和との積、BIT 内の累積値、更新やクエリの中間値と答えが `T` に収まる必要がある。
BIT は `T` の値を $3N$ 個保持する。

- `RangeAddRangeSumBIT<T> bit(n)`
  長さ `n` の零配列を作る。$O(N)$。
- `RangeAddRangeSumBIT<T> bit(values)`
  `vector<T>` の初期値から構築する。時間 $O(N)$、作業領域 $O(1)$。
- `int size() const`
  配列長を返す。$O(1)$。
- `T get(int k) const` / `bit[k]`
  `k` 番目の要素の値を返す。$O(\log N)$。
- `void set(int k, T x)`
  `k` 番目の要素を `x` に置き換える。$O(\log N)$。
- `void add(int l, int r, T x)`
  $[l,r)$ に `x` を加える。$O(\log N)$。
- `void add(int l, int r, T a, T b)`
  各 $i\in[l,r)$ に $ai+b$ を加える。$O(\log N)$。
- `T sum(int r) const`
  $[0,r)$ の和を返す。$O(\log N)$。
- `T sum(int l, int r) const`
  $[l,r)$ の和を返す。$O(\log N)$。

## 使い方
```cpp
RangeAddRangeSumBIT<long long> bit(5);
bit.add(1, 4, 2, 1);             // {0, 3, 5, 7, 0}
long long total = bit.sum(1, 4); // 15
```

左端 `l` から初項 `first`、公差 `d` の等差数列を加えるなら、`bit.add(l, r, d, first - d * l)` とする。

## 実装上の補足
$S(k)=k(k-1)/2$ とする。$[l,r)$ への一次関数加算による累積和の増分は、$l\le k\le r$ で $aS(k)+bk-aS(l)-bl$ となる。
傾き、切片、定数項の変化をまとめて 1 本の BIT で管理する。
両端からの更新経路が合流した後は、傾きと切片の変化が打ち消し合うため、定数項だけを更新する。
`get(k)` は傾きと切片の累積値から添字 `k` の値を直接求める。配列から構築するときは、初期値の差分を BIT の格納先に書き込んでから親へ足し上げる。
