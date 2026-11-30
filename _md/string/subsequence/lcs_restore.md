---
title: 最長共通部分列の添字復元
documentation_of: //string/subsequence/lcs_restore.cpp
---

## 説明
2つの文字列の最長共通部分列（LCS）を、両入力の添字の組として復元する。
長さだけを求める場合は `LCS_bit` を使う。

## できること
長い方の文字列長を $N$、短い方を $M$ とする。

- `vector<pair<int, int>> lcs_restore(const string& a, const string& b)`
  LCS をなす添字の組 `(i, j)` の列を返す。各組で `a[i] == b[j]` が成り立ち、両方の添字が狭義増加となる。最適解が複数ある場合はそのうちの1つを返す。
  時間 $O(NM/64+N\log N)$、作業領域 $O(M+\log N)$。一方が他方の接頭辞または接尾辞なら $O(N)$ 時間。

## 使い方
```cpp
string a = "abc", b = "ac";
auto indices = lcs_restore(a, b);  // (0, 0), (2, 1)
string common;
for (auto [i, j] : indices) common += a[i];
```

## 実装上の補足
共通接頭辞と共通接尾辞を先に確定し、残りの区間を Hirschberg 法で分割する。
両方の区間が64バイト以上なら `LCS_bit` と同じビット並列 DP を使い、文字の一致位置を表すマスクと DP 行の領域を再帰全体で再利用する。それより短い区間を含む場合は通常の1行 DP を使う。
