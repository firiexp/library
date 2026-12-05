---
title: 2次元Fenwick Tree(2D BIT)
documentation_of: //datastructure/range_query_2d/fenwick_tree_2d.cpp
---

## 説明
更新される点集合を先に登録してから構築する座標圧縮した 2 次元 BIT。
点加算と半開長方形和を扱う。

## できること
登録点数を $N$、異なる登録座標の個数を $P$ とする。

- `FenwickTree2D<T, Coord = int> fw`
  空の 2 次元 BIT を作る。$O(1)$
- `int add_point(Coord x, Coord y)`
  今後更新する可能性がある点 `(x, y)` を登録し、登録順の `0`-indexed ID を返す。重複登録にも別の ID を返す。償却 $O(1)$
- `void build()`
  登録済みの点から内部の座標圧縮を構築する。重複登録も扱える。呼び出しは1回に限る。$O(N\log N)$
- `void build(const vector<T>& initial_weights)`
  登録順に初期重みを与えて構築する。列の長さは登録点数以下とし、省略した末尾の重みは `0`。重複座標の重みは加算する。$O(N\log N)$
- `void add(Coord x, Coord y, T w)`
  登録済みの点 `(x, y)` に `w` を加える。未登録点は使えない。$O(\log^2 N)$
- `void prepare_updates()`
  構築後に ID ごとの更新先を前計算する。呼び出しは1回に限り、現在の重みは変えない。$O(N\log N)$、追加領域 $O(N+P\log P)$
- `void add(int id, T w)`
  `prepare_updates()` 後に、ID が指す点へ `w` を加える。同じ座標の ID は同じ点を更新する。$O(\log^2 P)$
- `T sum(Coord x, Coord y) const`
  半開長方形 `(-inf, x) x (-inf, y)` の総和を返す。$O(\log^2 N)$
- `T sum(Coord l, Coord d, Coord r, Coord u) const`
  半開長方形 `[l, r) x [d, u)` の総和を返す。`l <= r`、`d <= u` で使い、空長方形は `0` を返す。$O(\log^2 N)$

## 使い方
座標型 `Coord` の既定は `int`。64 ビット整数の座標を使うときは `long long` を指定する。
`T` は `0` が加算の単位元となり、`+=` と減算を使える可換群の型にする。
更新に使う全点を `add_point` で登録してから `build()` する。
`build()` 後は `add` と `sum` を任意順に呼べる。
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
登録点を $x$ 順に並べて重複を除き、$y$ 順に各 BIT ノードへ配る。保持領域は $O(N\log N)$。
初期重みが少ない場合は構築後に個別に加算し、多い場合は各行の重みをまとめて BIT を構築する。
ID による更新では同じ座標に登録した点の更新先を共有する。
