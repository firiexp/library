---
title: Wavelet Matrix のビット演算と座標圧縮
documentation_of: //datastructure/wavelet_matrix/wavelet_matrix_common.cpp
---

## 説明
`WaveletMatrix`、`WeightedWaveletMatrix`、`DynamicWeightedWaveletMatrix` などが使う内部部品。

## できること
- `void rank1_pair(row, row_pref, l, r, l1, r1)`
  ビット列 `row` とブロック単位の累積和 `row_pref` を使い、区間 $[0,l)$ と $[0,r)$ にある1の個数をそれぞれ `l1` と `r1` に代入する。$O(1)$
- `void compress_values(v, cur, vals)`
  長さ $N$ の配列 `v` を座標圧縮する。重複を除いた昇順の値列を `vals` に、`v[i]` に対応する `vals` の添字を `cur[i]` に格納する。時間は `bool` を除く64ビット以下の整数型で $O(N)$、それ以外の型で $O(N\log N)$。補助領域は $O(N)$。

## 実装上の補足
`bool` を除く64ビット以下の整数型では、`v` が昇順なら先頭から順に添字を決める。未整列なら、最大値と最小値の差に応じて次の方法を使う。

- 差が $N$ 以下なら、最小値からの差を添字にした表を作る。
- 差が $N$ を超える場合、$N \le 1024$ なら比較ソート、$N > 1024$ なら `cur` を作業領域に使う基数ソートで並べる。
