---
title: 多項式列の積
documentation_of: //fps/core/product_polynomials.cpp
---

## 説明
法 $998244353$ で複数の多項式の積を求める。必要な次数で打ち切ることもできる。

## できること
多項式の個数を $F$、入力係数の総数を $L$ とする。返す多項式は最高次側の 0 を取り除く。零多項式の係数列は空になる。

- `poly product_polynomials(vector<poly> factors)`
  すべての因子の積を返す。次数の合計は $2^{23}$ 未満とする。時間 $O(F+L\log^2 L)$、領域 $O(F+L)$
- `poly product_polynomials(vector<poly> factors, int degree_limit)`
  `degree_limit` を $D$ とし、積を $x^D$ で割った余りを返す。$D\geq 0$ とし、打ち切る前の各中間積の次数は $2^{23}$ 以下とする。時間 $O(F+L\log^2 L)$、領域 $O(F+L)$

## 使い方
因子がなければ積は $1$ となる。$D=0$ なら因子の個数によらず零多項式を返す。

```cpp
vector<poly> factors = { {1, 2}, {3, 4} };
auto product = product_polynomials(factors);  // {3, 10, 8}
auto low = product_polynomials(std::move(factors), 2);  // {3, 10}
```

## 実装上の補足
各因子の最低次を $k$ として $x^k$ をくくり出す。定数になった因子の積と $x$ のべきは最後にまとめて戻す。
小さな因子は直接掛ける。残りの因子と中間積は、次数以上で最小の 2 のべきごとにまとめる。

大きな中間積は NTT 後の値を保持する。変換長を 2 倍にするときは、元の評価点での値を再利用し、追加の評価点での値だけを求める。
次数と変換長が等しい場合は最高次の係数を別に保存し、定数項に折り返した分を補正する。
