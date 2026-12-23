---
title: LCS(bitset)
documentation_of: //string/subsequence/lcs_bit.cpp
---

## 説明
ビット並列 DP で2つの文字列の最長共通部分列（LCS）の長さを求める。
両入力の添字列が必要な場合は `lcs_restore` を使う。

## できること
長い方の文字列長を $N$、短い方を $M$ とし、短い方に現れるバイトの種類数を $K$ とする。

- `int LCS_bit(const string& s, const string& t)`
  `s` と `t` をバイト列として扱い、LCS の長さを返す。時間 $O(N\lceil M/64\rceil)$、作業領域 $O(K\lceil M/64\rceil)$。

## 使い方
```cpp
const string s = "abc", t = "ac";
int len = LCS_bit(s, t);
```

共通部分列 `"ac"` が最長なので、`len` は2となる。

## 実装上の補足
短い方の文字列に現れるバイトごとに、一致位置を表すビット列を作る。長い方の文字列を順に読み、一致位置があるときだけ DP 行を更新する。
GCC 系の x86_64 環境では CPU を実行時に判定し、AVX2 と POPCNT があれば64ビット語を4語ずつ、さらに AVX512F があれば8語ずつ処理する。短い行や端数の語、SIMD を使えない環境では1語ずつ処理する。
