---
title: 区間ソートと区間積が可能なセグメント木
documentation_of: //datastructure/segmenttree/sortable_segtree.cpp
---

## 説明
key と値を一緒に区間ソートし、区間積を求める。
非可換モノイドに対応し、積は列の左から右へ取る。

## できること
要素数を $N$、`key_upper` を $U$ とする。32 ビットの `int` では $N \le 2^{29}$ とする。
`M` にはモノイドを指定する。値のコピー、合成、単位元の生成には定数時間を仮定する。

- `SortableSegmentTree<M> seg(keys, values, key_upper = uint64_t(1) << 31)`
  同じ長さの `vector<int>` と `vector<M::T>` から構築する。$U \ge 1$ とし、各 key は $[0,U)$ 内の相異なる整数とする。時間・領域 $O(N)$
- `int size() const`
  要素数を返す。$O(1)$
- `void set(int i, int key, const T& value)`
  位置 `i` の key と値を置き換える。新しい key は $[0,U)$ に収まる非負の `int` で、ほかの位置の key と異なるものとする。$O(\log N+\log U)$
- `void sort_ascending(int l, int r)`
  `[l,r)` を key の昇順にソートする。$Q$ 回の操作通算で構築と合わせて償却 $O((N+Q)(\log N+\log U))$
- `void sort_descending(int l, int r)`
  `[l,r)` を key の降順にソートする。$Q$ 回の操作通算で構築と合わせて償却 $O((N+Q)(\log N+\log U))$
- `T all_query() const`
  現在の順序で配列全体の積を返す。$O(1)$
- `T query(int l, int r) const`
  現在の配列の半開区間 `[l,r)` の値を左から順に合成する。$O(\log N+\log U)$
- `pair<int,T> get(int i) const`
  位置 `i` の key と値を返す。$O(\log N+\log U)$
- `NodeStats node_stats() const`
  確保数・解放数・生存数・最大生存数・確保済みスロット数（`allocations`, `releases`, `live`, `peak_live`, `slots`）を返す。$O(1)$

## 使い方
`M` に値型 `T`、結合的な合成 `f(a, b)`、単位元を返す `e()` を定義する。
`T` にはコピー構築とコピー代入が必要で、デフォルト構築は不要。
次は文字列を key 順に並べ替えて連結する例。文字列の合成時間は長さに依存する。

```cpp
struct Concat {
    using T = string;
    static T f(const T& a, const T& b) { return a + b; }
    static T e() { return ""; }
};
SortableSegmentTree<Concat> seg({3, 0, 2}, {"A", "B", "C"}, 4);
seg.sort_ascending(0, 3);
string value = seg.query(0, 3);  // "BCA"
```

将来の更新 key の事前読み込みや座標圧縮は不要で、削除済み key は再利用できる。
同時に存在する同値 key の安定ソートは扱わない。

## 実装上の補足
各ブロックの正順・逆順の積を圧縮値域木に、ブロック間の積をセグメント木に持つ。
区間ソートではブロックを併合した後に境界に沿って積をまとめて更新する。`query` ではブロックを分割しない。
