---
title: modint(任意MOD)
documentation_of: //math/modular/modint_arbitrary.cpp
---

## 説明
実行時に MOD を設定する剰余整数を扱う。
固定 MOD 版と同じ演算を持ち、合成数の MOD にも対応する。整数タグを指定して複数の MOD を設定できる。

## できること
- `dynamic_mint::set_mod(mod)`
  MOD を設定する（`mod >= 1`）。使う前に呼ぶ。$O(1)$
- `dynamic_modint<Id> x`, `dynamic_mint x`
  タグ `Id` の MOD 上の値を作る。`dynamic_mint` は `dynamic_modint<-1>` の別名。負数もそのまま渡せる。$O(1)$
- `dynamic_mint::raw(v)`
  `0 <= v < MOD` を仮定してそのまま作る。$O(1)$
- `dynamic_mint::get_mod()`, `dynamic_mint::M()`
  現在の MOD を返す。$O(1)$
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

## 使い方
先に `dynamic_mint::set_mod(mod);` を呼んでから値を作る。
タグの MOD を変更したら、そのタグの値を作り直す。

```cpp
using A = dynamic_modint<0>;
using B = dynamic_modint<1>;
A::set_mod(7);
B::set_mod(11);
A a = 10;  // 3
B b = 10;  // 10
```

## 実装上の補足
乗算は `set_mod` で計算した 64 bit の逆数と `unsigned __int128` による Barrett reduction を使う。逆元は拡張ユークリッド互除法で求める。
