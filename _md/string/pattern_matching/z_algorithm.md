---
title: Z-Algorithm
documentation_of: //string/pattern_matching/z_algorithm.cpp
---

## 説明
文字列や配列について、列全体と各位置から始まる接尾辞の最長共通接頭辞長を求める。
別の列 `pattern` と `text` の各接尾辞の最長共通接頭辞長も求められる。

## できること
- `vector<int> z_algorithm(string_view s)`, `vector<int> z_algorithm(const vector<T>& s)`
  各位置 `i` に対し `s` と `s[i..)` の最長共通接頭辞長を返す。`res[0] = |s|`。$O(|s|)$
- `vector<int> z_match(text, pattern)`
  各位置 `i` に対し `pattern` と `text[i..)` の最長共通接頭辞長を返す。`string_view` 同士、または同じ要素型の `vector<T>` 同士を渡せる。$O(|\mathrm{text}|+|\mathrm{pattern}|)$

## 使い方
```cpp
auto z = z_algorithm(vector<int>{1, 2, 1, 2, 1});  // {5, 0, 3, 0, 1}
```

一致長がパターンの長さに等しい位置を集めると、パターン全体の出現位置が分かる。

```cpp
string_view text = "abacaba", pattern = "aba";
auto common = z_match(text, pattern);
vector<int> positions;
for (int i = 0; i < (int)text.size(); ++i) {
    if (common[i] == (int)pattern.size()) positions.push_back(i);
}
// positions = {0, 4}
```

## 実装上の補足
- `z_match` は等値比較だけを使い、NUL や `0xff` も通常の要素として扱う
- `z_match` の返却長は `text.size()`。空の `pattern` では全要素が `0` になり、末尾の一致位置 `text.size()` は含まない
