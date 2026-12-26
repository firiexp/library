---
title: AND畳み込み(Bitwise AND Convolution)
documentation_of: //math/convolution/and_convolution.cpp
---

## 説明
集合をビットマスクで表し、各集合 $S$ について AND 畳み込み
$$
c[S] = \sum_{A \land B = S} a[A] b[B]
$$
を求める。

## できること
入力の最大長以上の最小の 2 冪を $N$ とし、長さ $N$ まで 0 で補う。

- `void superset_zeta_transform(vector<T>& v)`
  各 `v[S]` を $S$ の上位集合に対応する要素の総和で置き換える。$O(N\log N)$
- `void superset_mobius_transform(vector<T>& v)`
  `v` に `superset_zeta_transform` の逆変換を適用する。$O(N\log N)$
- `vector<T> and_convolution(vector<T> a, vector<T> b)`
  長さ $N$ の AND 畳み込みを返す。両方の入力が空なら `{0}` を返す。$O(N\log N)$

## 使い方
`T{}` を加法の単位元とし、ゼータ変換には `+=`、逆変換には `-=` を使う。
畳み込みにはさらに `*=` が必要。加法は可換群をなし、乗法は加法に対して分配的であること。

```cpp
vector<long long> a = {1, 2, 3, 4};
vector<long long> b = {1, 1, 1, 1};
auto c = and_convolution(a, b);  // {18, 8, 10, 4}
```

## 実装上の補足
`modint<M>` で $1 \le M \le 2^{31}$ のとき、AVX2 対応の環境では変換を並列化する。
`FIRIEXP_DISABLE_SIMD` を定義するとスカラー実装を使う。
