---
title: 最小巡回シフト
documentation_of: //string/suffix/minimum_rotation.cpp
---

## 説明
列を巡回シフトしたとき、辞書順で最小になる開始位置を求める。

## できること
列の長さを $N$ とし、$N$ は `INT_MAX` 以下とする。最小の巡回シフトが複数ある場合は最も小さい添字を返す。空列には `0` を返す。

- `int minimum_rotation_index(const string& s)`
  各バイトを符号なし整数として比較し、最小の巡回シフトの開始位置を返す。時間 $O(N)$、追加領域 $O(1)$
- `int minimum_rotation_index(const vector<T>& s)`
  要素の `<` で比較し、最小の巡回シフトの開始位置を返す。`<` は厳密弱順序を定めるものとする。時間 $O(N)$、追加領域 $O(1)$

## 使い方
`vector<char>` は処理系の `char` の符号に従う。符号なしのバイト順で比較するには `string` を使う。

```cpp
string s = "baba";
int i = minimum_rotation_index(s);                 // 1
string smallest = s.substr(i) + s.substr(0, i);    // "abab"
```

## 実装上の補足
二つの候補の先頭を比べ、先頭が同じときだけ共通接頭辞の長さを使って候補を飛ばす。
例のようにシフト後の列も作る場合は別途 $O(N)$ の領域を使う。
