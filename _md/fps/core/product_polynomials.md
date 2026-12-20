---
title: 多項式列の積
documentation_of: //fps/core/product_polynomials.cpp
---

## 説明
複数の多項式の積を求める。
次数が小さい2個を順に掛け合わせ、長い中間結果へ短い多項式を繰り返し掛ける処理を避ける。

## できること
多項式の個数を $F$、入力係数数の合計を $L$、次数上限 `degree_limit` を $D$ とする。

- `poly product_polynomials(vector<poly> factors)`
  全ての多項式の積を返す。時間 $O(F+L\log^2 L)$、領域 $O(F+L)$

- `poly product_polynomials(vector<poly> factors, int degree_limit)`
  積を $x^D$ で割った余りを返す。$D\geq0$ とする。最高次側の0を除いた係数列を返す。時間 $O(F+L\log^2 L)$、領域 $O(F+L)$

## 使い方
`poly` の列を渡す。
法は `998244353` 固定。
次数無指定なら入力の次数合計を $2^{23}$ 未満、指定時は切り詰め前の各中間積の次数を $2^{23}$ 以下とする。

```cpp
vector<poly> factors;
factors.emplace_back(vector<mint>{1, 2});
factors.emplace_back(vector<mint>{3, 4});
auto product = product_polynomials(factors); // {3, 10, 8}
auto low = product_polynomials(move(factors), 2); // {3, 10}
```

## 実装上の補足
各因子の最低次を $k$ として $x^k$ をくくり出し、定数になった因子を先にまとめて掛ける。
残りの因子と中間積をそれぞれ次数の昇順に並べ、両列の先頭から次数の小さい方を2回取り出して掛ける。
くくり出した $x^k$ は最後にまとめて戻す。
