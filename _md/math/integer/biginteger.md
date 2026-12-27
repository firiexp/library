---
title: 多倍長整数(BigInteger)
documentation_of: //math/integer/biginteger.cpp
---

## 説明
符号付き多倍長整数を扱う。

## できること
`Z` は `BigInteger` または `HexBigInteger`、`T` は組込み整数型とする。`x`、`y` は `Z` 型の整数とする。
$N$ を入力の桁数とする。二つの整数を扱うときは長い方の桁数を使う。
文字列の基数 `base` は $2$ 以上 $36$ 以下とする。省略すると `BigInteger` は $10$ 進、`HexBigInteger` は $16$ 進になる。
基数変換の計算量に使う $C(N)$ は、`BigInteger` の $10$ 進と `HexBigInteger` の $2,4,8,16,32$ 進で $N$、それ以外で $N\log^2 N$ とする。

- `Z()`
  $0$ を作る。$O(1)$
- `Z(T value)`、`x = value`
  組込み整数型 `T` の値から構築・代入する。$O(1)$
- `Z(const string& s, int base)`
  `s` は `base` 進の整数を表す文字列とする。先頭に `+` や `-` を付けてもよい。$O(C(N))$
- `bool assign(const string& s, int base)`
  同じ形式の `s` を代入し、成功なら `true` を返す。基数か文字列が不正なら値を $0$ にして `false` を返す。$O(C(N))$
- `bool is_zero()`
  `x == 0` なら `true` を返す。$O(1)$
- `bool is_negative()`
  `x < 0` なら `true` を返す。$O(1)$
- `Z abs()`
  絶対値を返す。$O(N)$
- `string to_string(int base)`
  `base` 進の文字列を返す。英字は小文字を使う。$O(C(N))$
- `optional<T> to_integral<T>()`
  `x` を `T` に変換する。負数から符号なし型への変換など、範囲外なら `nullopt` を返す。$O(1)$
- `x + y`、`x - y`
  和、差を返す。$O(N)$
- `x * y`
  積を返す。$O(N\log N)$
- `x / y`、`x % y`
  `y != 0` とする。`/` は商を $0$ 方向に丸め、`%` はそのときの余りを返す。$O(N\log N)$
- `pair<Z, Z> divmod(x, y)`
  `y != 0` のとき、`{x / y, x % y}` を返す。$O(N\log N)$
- `pair<Z, Z> floor_divmod(x, y)`
  `y != 0` とする。負の無限大方向に丸めた商と余りを返す。$0$ でない余りは `y` と同符号。$O(N\log N)$
- `x << k`
  $k\ge 0$ とし、$x\cdot 2^k$ を返す。`BigInteger` は $O((N+k)\log(N+k))$、`HexBigInteger` は $O(N+k)$
- `x >> k`
  $k\ge 0$ とし、$\lfloor x/2^k\rfloor$ を返す。`BigInteger` は $O(N\log N)$、`HexBigInteger` は $O(N)$
- `x < y`、`x <= y`、`x > y`、`x >= y`、`x == y`、`x != y`
  値を比較する。$O(N)$

## 使い方
$10$ 進の入出力には `BigInteger`、$16$ 進の入出力には `HexBigInteger` を使う。
文字列が正しいか分からない場合は `assign` で読み込む。
`util/basic/fastio.cpp` の `Scanner` と `Printer` では、既定の基数で読み書きできる。

```cpp
Scanner in;
Printer out;
BigInteger a, b;
in.read(a, b);
auto [q, r] = divmod(a, b);
out.puts(q, r);
```

四則演算、剰余、シフトには複合代入演算子も使える。
`T` は標準の整数型とし、処理系が対応していれば `__int128` と `unsigned __int128` も使える。
`bool` に変換できる値は $0$ と $1$ だけ。

## 実装上の補足
乗算には桁数に応じて筆算、Karatsuba 法、NTT を使い分ける。除算には Knuth 法や Newton 法を使う。
基数変換の分割統治でも乗除算を使うため、途中の計算を含めて NTT の変換長を $2^{21}$ 以下に収める必要がある。
