---
title: modint(任意MOD)
documentation_of: //math/modular/modint_arbitrary.cpp
---

## 説明
実行時に法 $M$ を指定して剰余整数を扱う。合成数も法に使える。整数のタグ `Id` ごとに異なる法を設定できる。

## できること
- `dynamic_mint::set_mod(unsigned mod)`
  $M$ を `mod` に設定する。`mod` は $1$ 以上とする。$O(1)$
- `dynamic_modint<Id> x(v)`、`dynamic_mint x(v)`
  整数 $v$ を $M$ で割った余りを $0$ 以上 $M$ 未満の値として保持する。引数を省くと $0$ になる。$O(1)$
- `dynamic_mint::raw(int v)`
  $0 \le v < M$ を満たす値から剰余を計算せずに作る。$O(1)$
- `dynamic_mint::get_mod()`、`dynamic_mint::M()`
  現在の法を返す。$O(1)$
- `x.value()`、`x.val`
  `x` が保持する値を参照する。$O(1)$
- `-x`、`x + y`、`x - y`、`x += y`、`x -= y`
  符号反転、加算、減算を行う。$M \le 2^{31}$ とする。$O(1)$
- `++x`、`x++`、`--x`、`x--`
  $1$ を加えるか引く。$O(1)$
- `x * y`、`x *= y`
  乗算を行う。$O(1)$
- `x / y`、`x /= y`
  `x` に `y` の逆元を掛ける。`y` と $M$ は互いに素とする。$O(\log M)$
- `x.pow(n)`
  $x^n$ を返す。$n \ge 0$ とする。$O(\log n)$
- `x.inv()`
  `x` の逆元を返す。`x` と $M$ は互いに素とする。$O(\log M)$
- `x == y`、`x != y`
  値が等しいか、異なるかを判定する。$O(1)$
- `os << x`
  `x` が保持する値を出力ストリーム `os` に書き込む。$O(1)$
- `is >> x`
  入力ストリーム `is` から `long long` 型の整数を読み、その値を $M$ で割った余りを `x` に代入する。$O(1)$

## 使い方
`dynamic_mint` は `dynamic_modint<-1>` の別名である。値を作る前にタグごとに `set_mod` を呼ぶ。法を変更したら、そのタグの値を作り直す。

```cpp
using A = dynamic_modint<0>;
using B = dynamic_modint<1>;
A::set_mod(7);
B::set_mod(11);
A a = 10;
B b = 10;
```

## 実装上の補足
`unsigned __int128` が使える環境では乗算に Barrett 還元を使う。使えない環境では 64 ビットの積を $M$ で割った余りを求める。逆元は拡張ユークリッド互除法で求める。
