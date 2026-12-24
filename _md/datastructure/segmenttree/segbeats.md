---
title: Segment Tree Beats!
documentation_of: //datastructure/segmenttree/segbeats.cpp
---

## 説明
配列に対する区間更新と、区間の総和・最小値・最大値のクエリを扱う。

## できること
配列長を $N$ とする。$0 \le l \le r \le N$ の範囲で区間を指定する。
更新後の各要素と、クエリで求める総和が `T` に収まるようにする。

- `SegmentTreeBeats<T> seg(v)`
  配列 `v` から構築する。$N \le 2^{29}$ とする。$O(N)$
- `int size() const`
  配列の長さを返す。$O(1)$
- `void chmin(int l, int r, T x)`
  区間 `[l, r)` の各値 $a_i$ を $\min(a_i, x)$ にする。償却 $O(\log^2 N)$
- `void chmax(int l, int r, T x)`
  区間 `[l, r)` の各値 $a_i$ を $\max(a_i, x)$ にする。償却 $O(\log^2 N)$
- `void add(int l, int r, T x)`
  区間 `[l, r)` の各値に `x` を加える。$O(\log N)$
- `void set(int k, T x)`
  位置 `k` の値を `x` に置き換える。$O(\log N)$
- `void assign(int l, int r, T x)`
  区間 `[l, r)` の各値に `x` を代入する。$O(\log N)$
- `T sum(int l, int r)`
  区間 `[l, r)` の総和を返す。$O(\log N)$
- `T range_min(int l, int r)`
  区間 `[l, r)` の最小値を返す。空区間なら `std::numeric_limits<T>::max()` を返す。$O(\log N)$
- `T range_max(int l, int r)`
  区間 `[l, r)` の最大値を返す。空区間なら `std::numeric_limits<T>::lowest()` を返す。$O(\log N)$
- `T get(int i)`
  添字 `i` の値を返す。$O(\log N)$
- `T all_sum() const`
  配列全体の総和を返す。$O(1)$
- `T all_min() const`
  配列全体の最小値を返す。空なら `std::numeric_limits<T>::max()` を返す。$O(1)$
- `T all_max() const`
  配列全体の最大値を返す。空なら `std::numeric_limits<T>::lowest()` を返す。$O(1)$

## 使い方
```cpp
SegmentTreeBeats<long long> seg({2, -1, 5, 3});

seg.assign(1, 3, 4);
seg.add(0, 2, -3);
long long lo = seg.range_min(0, 3);  // -1
long long hi = seg.range_max(0, 3);  // 4
long long sum = seg.all_sum();       // 7
long long value = seg.get(1);        // 1
```

## 実装上の補足
$N > 0$ のとき、長さ $2N$ の配列に木を格納する。葉は左から順に最下段とその一段上に並べる。
各ノードに最小値・最大値とそれぞれの個数、次小値・次大値を持つ。
区間の左端か右端をまたぐノードを深さごとに処理する。両端をまたぐノードでは、遅延更新の伝播と再集計をそれぞれ 1 回で済ませる。

計算量の分析は[原著資料](https://ruogu-alter.github.io/2020/04/07/segment-tree-beats/segment_tree_beats.pdf)と[著者による補足](https://jiry-2.blog.uoj.ac/blog/1404)を参照。
