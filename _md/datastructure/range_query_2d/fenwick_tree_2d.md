---
title: 2次元Fenwick Tree(2D BIT)
documentation_of: //datastructure/range_query_2d/fenwick_tree_2d.cpp
---

## 説明
あらかじめ登録した点の重みを更新し、任意の半開長方形に含まれる点の重みの総和を求める。

## できること
登録点数を $N$、異なる座標対 $(x,y)$ の個数を $P$ とする。

- `FenwickTree2D<T, Coord = int> fw`
  空の 2 次元 BIT を作る。$O(1)$
- `int add_point(Coord x, Coord y)`
  今後更新する可能性がある点 `(x, y)` を登録し、登録順の `0`-indexed ID を返す。重複登録にも別の ID を返す。償却 $O(1)$
- `void build()`
  登録した点の重みをすべて $0$ として構築する。$O(N\log P)$
- `void build(const vector<T>& initial_weights)`
  登録順に初期重みを与えて構築する。列の長さは登録点数以下とし、省略した末尾の重みは `0`。同じ座標の重みは合算する。$O(N\log P)$
- `void add(Coord x, Coord y, T w)`
  登録済みの点 `(x, y)` に `w` を加える。$O(\log^2 P)$
- `void prepare_updates()`
  構築後に ID ごとの更新先を前計算する。現在の重みは変えない。呼び出しは 1 回に限る。$O(N\log P)$、追加領域 $O(N+P\log P)$
- `void add(int id, T w)`
  `prepare_updates()` 後に、ID が指す点へ `w` を加える。同じ座標の ID は同じ点を更新する。$O(\log^2 P)$
- `T sum(Coord x, Coord y) const`
  座標 $(s,t)$ が $s<x$ かつ $t<y$ を満たす点の重みの総和を返す。$O(\log^2 P)$
- `T sum(Coord l, Coord d, Coord r, Coord u) const`
  半開長方形 $[l,r)\times[d,u)$ 内の重みの総和を返す。$l\le r$、$d\le u$ が必要で、空なら $0$ を返す。$O(\log^2 P)$

## 使い方
座標型 `Coord` の既定は `int`。64 ビット整数の座標を使うときは `long long` を指定する。
重みの型 `T` は `0` が加算の単位元となり、`+=` と減算を使える可換群の型にする。整数を使う場合は途中の和や差も `T` に収まる必要がある。
更新に使う全点を `add_point` で登録してから、どちらかの `build` を 1 回だけ呼ぶ。
構築後は座標を指定する `add` と `sum` を任意の順で呼べる。
初期点を先に登録し、その後に将来の更新点を登録すると、`build(initial_weights)` に初期点だけの重みを渡せる。初期値がない場合は `build()` を使う。

同じ登録点への更新が多い場合は、`prepare_updates()` で更新先を保存できる。座標による加算と併用でき、ID はそのインスタンス内で有効である。
更新が少ない場合は、前計算をせず座標による `add` を使う。

```cpp
FenwickTree2D<long long, long long> fw;
long long x = 3'000'000'000LL;
int id = fw.add_point(x, 3);
fw.build(vector<long long>{5});
fw.prepare_updates();
fw.add(id, 7);
long long total = fw.sum(x, 0, x + 1, 4);  // 12
```

## 実装上の補足
登録点をマージソートしながら同座標を統合し、$x$ 方向の BIT 区間ごとに $y$ 順位と重みを連続配列へ並べて構築する（保持領域 $O(N+P\log P)$）。
64 ビット以下の整数座標と順位列は上位ビットのバケットで探索範囲を絞ってから二分探索する。
`prepare_updates()` では同座標の ID が同じ更新先を共有する。
