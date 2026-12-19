---
title: 相異なる部分列の個数
documentation_of: //string/subsequence/count_distinct_subsequences.cpp
---

## 説明
文字列や配列の相異なる非空部分列の個数を求める。

## できること
入力の長さを $N$ とする。

- `Count count_distinct_subsequences<Count>(string_view s)`
  文字列の非空部分列の個数を返す。$O(N)$
- `Count count_distinct_subsequences<Count>(const vector<T>& a)`
  配列の非空部分列の個数を返す。64 ビット以下の整数型では期待 $O(N)$、それ以外の型では $O(N \log N)$

## 使い方
`Count` には `long long` や `mint` などを指定する。配列版で 64 ビット以下の整数型以外を使う場合、要素型 `T` は `<` と `==` で比較できるものとする。

```cpp
string s = "aba";
long long c1 = count_distinct_subsequences<long long>(s);  // 6
mint c2 = count_distinct_subsequences<mint>(s);
vector<long long> a = {1000000000000LL, -5, 1000000000000LL};
long long c3 = count_distinct_subsequences<long long>(a);  // 6
```

## 実装上の補足
直前の出現時の個数を引いて重複を除く DP を行うため、`Count` の中間値は答えの 2 倍程度まで増える。
64 ビット以下の整数配列では値域が狭いとき配列の直接参照、広いときはハッシュ表を使い、それ以外の型は座標圧縮を使う。
