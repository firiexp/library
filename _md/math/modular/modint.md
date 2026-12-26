---
title: modint(固定MOD)
documentation_of: //math/modular/modint.cpp
---

## 説明
テンプレート引数で MOD を固定した剰余整数を扱う。
`+ - * /`、累乗、逆元、インクリメントを持ち、合成数の MOD にも対応する。

## できること
- `modint<MOD> x`, `mint x`
  `MOD` 上の値を作る。負数もそのまま渡せる。$O(1)$
- `modint<MOD>::raw(v)`
  `0 <= v < MOD` を仮定してそのまま作る。$O(1)$
- `modint<MOD>::get_mod()`, `modint<MOD>::M()`
  MOD を返す。$O(1)$
- `x.value()`, `x.val`
  保持している値を返す。$O(1)$
- `-x`, `x + y`, `x - y`, `x += y`, `x -= y`
  加減算・符号反転を行う。MOD は $2^{31}$ 以下とする。$O(1)$
- `++x`, `x++`, `--x`, `x--`
  1 増減する。$O(1)$
- `x * y`, `x *= y`
  乗算を行う。$O(1)$
- `x / y`, `x /= y`
  `x` を `y` で割る。`y` と `MOD` が互いに素である必要がある。$O(\log \mathrm{MOD})$
- `x.pow(n)`
  $x^n$ を返す。`n >= 0` が必要。$O(\log n)$
- `x.inv()`
  逆元を返す。`x` と `MOD` が互いに素である必要がある。$O(\log \mathrm{MOD})$
- `x == y`, `x != y`
  値を比較する。$O(1)$
- `os << x`, `is >> x`
  標準ストリーム（`ostream` / `istream`）へ値を出力・入力する。$O(1)$

## 使い方
`math/modular/modint.cpp` を読み込む前に `MOD` を定義すると、`mint` を `modint<MOD>` の別名として使える。
`snippets/template.cpp` の `MOD` は `int` 型で、既定値は `998244353`。

`util/basic/fastio.cpp` の `Scanner in` と `Printer out` では `in >> x` と `out << x` で `mint` を読み書きできる。

```cpp
mint a = 3, b = 5;
mint c = (a + b) / mint(2);  // 4
mint d = a.pow(4);           // 81
```
