---
title: 文字列のrun列挙
documentation_of: //string/suffix/enumerate_runs.cpp
---

## 説明
文字列の中で、最小周期の2倍以上の長さを持ち、同じ周期のまま左右へ延長できない区間 (run) を列挙する。

## できること
文字列の長さを $N$ とする。文字は符号なしバイトとして扱う。

- `vector<Run> enumerate_runs(const string& s)`
  各 run を `(period, l, r)` の辞書順で、重複なく返す。時間・領域ともに $O(N)$
- `Run::period`
  部分文字列 `s[l..r)` の最小周期
- `Run::l`, `Run::r`
  run の半開区間。`r - l >= 2 * period` を満たす

## 使い方
```cpp
auto runs = enumerate_runs("ababab");  // {(2, 0, 6)}
```

## 実装上の補足
接尾辞順位の単調スタック 2 本で Lyndon 根の候補を求め、正順・逆順の `SuffixArrayQuery` で左右の延長長を得る。
最初の 1 周期に属する代表だけを残し、周期ごとの単方向リストに詰めることでソートなしに整列している。
