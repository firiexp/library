---
title: 奇数 mod の Montgomery 乗算
documentation_of: //math/internal/montgomery.cpp
---

## 説明
`pow_` や `mod_sqrt` が同じ奇数 mod $M$ で積や累乗を繰り返すときに使う内部実装。
$B$ を符号なし整数型 `U` のビット数、$R=2^B$ とする。
整数 $x$ の Montgomery 表現 $a$ は $a\equiv xR\pmod M$ を満たす。

## できること
- `modular_detail::Montgomery<U, lazy> c(m)`
  $3$ 以上の奇数 `m` を mod $M$ に設定する。`U` は 32 ビットの `unsigned` または 64 ビットの `unsigned long long`、`lazy` の既定値は `false`。`lazy = true` にする場合は $M<R/4$ とする。$O(1)$
- `c.encode(x)`
  `U` 型の整数 `x` を Montgomery 表現に変換する。$O(1)$
- `c.mul(x, y)`
  Montgomery 表現の `x` と `y` の積を同じ表現で返す。$O(1)$
- `c.normalize(x)`
  `lazy = true` で得られた値 `x` を $0$ 以上 $M$ 未満の代表元にそろえる。$O(1)$
- `c.power(x, n)`
  `unsigned long long` 型の指数 $n$ を指定する。Montgomery 表現の `x` を $n$ 乗し、同じ表現で返す。$O(\log n)$
- `c.is_one(x)`
  `x` が $1$ を表していれば `true` を返す。$O(1)$
- `c.decode(x)`
  Montgomery 表現の `x` を $0$ 以上 $M$ 未満の整数に戻す。$O(1)$

## 使い方
`encode` で変換した値を使って計算し、最後に `decode` で戻す。
`lazy = true` のときは乗算結果が $2M$ 未満になり同じ値に複数の表現があるため、Montgomery 表現のまま比べる場合は `normalize` でそろえるか、`decode` で戻した整数を比べる。

```cpp
modular_detail::Montgomery<unsigned> c(998244353);
auto x = c.encode(3);
unsigned y = c.decode(c.power(x, 10));
```
