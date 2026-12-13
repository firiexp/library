---
title: 最長共通接頭辞・部分文字列の辞書順比較
documentation_of: //string/suffix/suffix_array_query.cpp
---

## 説明
与えられた文字列や配列を前処理し、指定した2つの位置からの最長共通接頭辞の長さを求める。
部分文字列の辞書順比較にも対応する。

## できること
入力列の長さを $N$ とする。

- `SuffixArrayQuery q(s)`
  `string` または `vector<T>` から構築する。時間・領域は $O(N\log N)$
- `SuffixArrayQuery q(sa)`
  構築済みの `SuffixArray` から構築する。構築後は `sa` に依存しない。時間・領域は $O(N\log N)$
- `int suffix_rank(int i) const`
  `s[i..N)` の辞書順の順位を $[0, N)$ で返す。$O(1)$
- `int lce(int i, int j) const`
  `s[i..N)` と `s[j..N)` の最長共通接頭辞の長さを返す。$O(1)$
- `pair<int, int> equal_range(int l, int r) const`
  `s[l..r)` を接頭辞に持つ接尾辞の順位範囲を半開区間で返す。$O(\log N)$
- `int compare(int l1, int r1, int l2, int r2) const`
  `s[l1..r1)` と `s[l2..r2)` を辞書順で比較し、小さい・等しい・大きい場合にそれぞれ `-1`・`0`・`1` を返す。$O(1)$

## 使い方
`lce`、`equal_range`、`compare` の添字は $0$ 以上 $N$ 以下、区間は半開区間で指定する。空区間や末尾 $N$ も指定できる。
文字列は符号なし byte 順で比較する。

```cpp
SuffixArray sa("banana");
SuffixArrayQuery q(sa);
auto [l, r] = q.equal_range(1, 4);  // "ana"
vector<int> positions;
for (int i = l; i < r; ++i) positions.push_back(sa[i]);  // {3, 1}
int common = q.lce(sa[l], sa[r - 1]);                                // 3
int order = q.compare(sa[l], sa[l] + 3, sa[r - 1], sa[r - 1] + 3);   // 0
```

## 実装上の補足
Suffix Array の逆順列で位置を順位に変換し、隣接する接尾辞の LCP 長を Sparse Table に持つ。
`equal_range` はこの Sparse Table 上で二分探索して両端を求める。
