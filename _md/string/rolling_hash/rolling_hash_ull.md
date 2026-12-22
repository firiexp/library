---
title: ローリングハッシュ（mod 2^61-1）
documentation_of: //string/rolling_hash/rolling_hash_ull.cpp
---

## 説明
mod $2^{61}-1$ で文字列や整数列の区間のハッシュを求める。

## できること
`s` は文字列（文字列リテラル・`string`・`string_view`）または 64 ビット以下の整数型の `vector<T>` とする。

- `RollingHashUll rh`
  空列のハッシュを構築する。$O(1)$
- `RollingHashUll rh(s)`
  列 `s` の各接頭辞のハッシュを構築する。$O(|s|)$
- `RollingHashUll::Repeat rep(n)`
  同じ値を $n$ 回まで繰り返す列のハッシュを求めるための表を作る。時間・空間 $O(n)$
- `ull Repeat::get(T x, int len) const`
  64 ビット以下の整数 `x` を `len` 回繰り返した列のハッシュを返す。$0 \le \mathrm{len} \le n$ とする。$O(1)$
- `static void reserve_powers(size_t n)`
  base の $n$ 乗までを共有の冪テーブルに用意する。拡張時は $O(n)$
- `ull get(int l, int r) const`
  半開区間 `s[l, r)` のハッシュを返す。$O(1)$
- `static ull val(s)`
  列全体のハッシュを返す。時間 $O(|s|)$、追加領域 $O(1)$
- `static ull concat(ull h1, ull h2, int len2)`
  ハッシュ `h1` の列の後ろに、長さ `len2`・ハッシュ `h2` の列をつないだときのハッシュを返す。冪テーブルに `len2` 乗まであれば $O(1)$、拡張する場合は $O(\mathrm{len2})$
- `int lcp(int l1, int r1, const RollingHashUll& other, int l2, int r2) const`
  自身の列の `[l1, r1)` と `other` の列の `[l2, r2)` の最長共通接頭辞長を返す。短い方の区間長を $L$ として $O(\log L)$
- `static ull& B()`
  使用中の base を返す。$O(1)$
- `static vector<ull>& p()`
  添字 $i$ に base の $i$ 乗を mod $2^{61}-1$ で格納した冪テーブルを返す。$O(1)$

## 使い方
`RollingHashUll rh(s);` で構築し、`get` や `lcp` で区間のハッシュや最長共通接頭辞長を求める。
文字列と `char`・`signed char`・`unsigned char` の列は符号なしバイト列として扱い、他の整数は mod $2^{61}-1$ の最小非負剰余として扱う。
`rep.get(x, len)` では、異なる `x` に同じ表を使える。
`concat` には同じ base で計算したハッシュを渡す。

```cpp
RollingHashUll a("banana"), b("ananas");
bool same = a.get(1, 6) == b.get(0, 5);  // true
int length = a.lcp(1, 6, b, 0, 6);       // 5
```

## 実装上の補足
すべての `RollingHashUll` インスタンスは初回に乱択した base と冪テーブルを共有する。ハッシュや冪テーブル、`Repeat` の表を使う間は base を変えない。
