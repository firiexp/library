---
title: 最長共通部分列の添字復元
documentation_of: //string/subsequence/lcs_restore.cpp
---

## 説明
2つの文字列の最長共通部分列（LCS）を、両入力の添字の組として復元する。
長さだけを求める場合は `LCS_bit` を使う。

## できること
長い方の文字列長を $N$、短い方を $M$ とし、短い方に現れるバイトの種類数を $K$ とする。

- `vector<pair<int, int>> lcs_restore(const string& a, const string& b)`
  LCS をなす添字の組 `(i, j)` の列を返す。各組で `a[i] == b[j]` が成り立ち、両方の添字が狭義増加となる。最適解が複数ある場合はそのうちの1つを返す。
  時間 $O(N\lceil M/64\rceil+M\log N)$、作業領域 $O(K\lceil M/64\rceil+\log N)$。一方が他方の部分列なら $O(N)$ 時間。

## 使い方
```cpp
string a = "abc", b = "ac";
auto indices = lcs_restore(a, b);
string common;
for (auto [i, j] : indices) common += a[i];
```

`indices` に `(0, 0)` と `(2, 1)` が順に入り、`common` は `"ac"` となる。

## 実装上の補足
共通接頭辞と共通接尾辞を確定し、残った区間を末尾から照合する。
短い方の残りをすべて対応付けられなければ、前後からビット並列 DP を行い、Hirschberg 法の分割点を求める。
DP 行が64ビットに収まる区間では、行が変化した位置だけを記録して復元する。
