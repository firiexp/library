---
title: 両端操作付き回文木
documentation_of: //string/palindrome/palindromic_tree_deque.cpp
---

## 説明
文字列の両端で1文字ずつ追加・削除しながら、回文部分文字列の種類数と、先頭・末尾にある最長の回文の長さを求める。

## できること
`char` で表せる256通りの値をすべて文字として使える。これまでの文字列の最大長を $N$ とすると、使用領域は $O(N)$。

- `PalindromicTreeDeque tree`
  空の文字列から始める。$O(1)$
- `void push_front(char c)`
  先頭に `c` を追加する。償却 $O(1)$
- `void push_back(char c)`
  末尾に `c` を追加する。償却 $O(1)$
- `void pop_front()`
  先頭の1文字を削除する。文字列は空でないこと。償却 $O(1)$
- `void pop_back()`
  末尾の1文字を削除する。文字列は空でないこと。償却 $O(1)$
- `int distinct_count() const`
  現在の文字列に現れる空でない回文部分文字列の種類数を返す。$O(1)$
- `int longest_prefix() const`
  最長回文接頭辞の長さを返す。空文字列なら `0`。$O(1)$
- `int longest_suffix() const`
  最長回文接尾辞の長さを返す。空文字列なら `0`。$O(1)$

## 使い方
長さ 4 の窓を `"abba"` から `"bbac"` に1文字ずらす例。

```cpp
PalindromicTreeDeque tree;
for (char c : std::string("abba")) tree.push_back(c);
tree.push_back('c');
tree.pop_front();
int count = tree.distinct_count();   // 4 ("a", "b", "c", "bb")
int prefix = tree.longest_prefix();  // 2 ("bb")
int suffix = tree.longest_suffix();  // 1 ("c")
```

## 実装上の補足
文字列をリングバッファに格納する。各節点には最初の遷移先を直接記録する。遷移が増えたら文字の上位4ビットで引く表を作り、上位4ビットが同じ文字には下位4ビットで引く表を追加する。空になった表と削除した節点は再利用する。

