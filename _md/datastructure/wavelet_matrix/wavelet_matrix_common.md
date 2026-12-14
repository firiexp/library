---
title: Wavelet Matrix のビット演算と座標圧縮
documentation_of: //datastructure/wavelet_matrix/wavelet_matrix_common.cpp
---

## 説明
`WaveletMatrix`、`WeightedWaveletMatrix`、`DynamicWeightedWaveletMatrix` が使う内部部品。

## できること
- ビット列の指定した 2 か所で、それぞれの位置より前にある 1 の個数を求める。$O(1)$
- 長さ $N$ の配列を座標圧縮し、各要素の圧縮後の添字と昇順の値列を求める。$O(N\log N)$
