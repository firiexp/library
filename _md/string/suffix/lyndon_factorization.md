---
title: Lyndon分解(Lyndon Factorization)
documentation_of: //string/suffix/lyndon_factorization.cpp
---

## 説明
文字を符号なしバイトとして比較し、文字列を辞書順で非増加となる Lyndon word の列に一意に分解する。

## できること
- `vector<pair<int, int>> lyndon_factorization(const string& s)`
  各因子の半開区間 `[l, r)` を順に返す。空文字列なら空配列を返す。文字列の長さは `INT_MAX` 以下とする。$O(|s|)$

## 使い方
返り値の各区間を `s.substr(l, r - l)` として取り出せる。

```cpp
auto segs = lyndon_factorization(s);
for (auto &&[l, r] : segs) {
    string t = s.substr(l, r - l);
}
```

## 実装上の補足
Duval 法を使う。内部部品 `util/internal/sse2.cpp` で `FIRIEXP_HAS_SSE2` が `1` の場合は、SSE2 で 16 バイトずつ比較して遷移と一致長の走査をまとめる。残りが 16 バイト未満の場合や SIMD が無効な場合は 1 バイトずつ比較する。
