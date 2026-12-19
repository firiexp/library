---
title: 線形領域の永続キュー (push, front 高速)
documentation_of: //datastructure/container/skew_persistent_queue.cpp
---

## 説明
任意のバージョンから分岐できる永続キュー。更新回数に対して線形領域で動作する。
[倍増法による永続キュー](persistent_queue.cpp.html)と比べ、`push`・`front` が定数時間でメモリも少ない一方、`pop` には最悪対数時間かかる。

## できること
初期状態は空のバージョン 0。更新のたびに新しいバージョンを作り、作成順に番号を付ける。更新回数を $Q$ とし、全体の使用領域は $O(Q)$。

- `SkewPersistentQueue<T> q(int updates = 0)`
  空のバージョン 0 を作る。`updates` に更新回数の見積もりを渡すと領域を事前確保する。$O(1)$
- `int push(int version, const T &value)`
  `version` の末尾に `value` を追加した新しいバージョン番号を返す。償却 $O(1)$
- `int pop(int version)`
  `version` の先頭を削除した新しいバージョン番号を返す。空でないこと。償却 $O(\log Q)$
- `T front(int version) const`
  `version` の先頭要素を返す。空でないこと。$O(1)$
- `T back(int version) const`
  `version` の末尾要素を返す。空でないこと。$O(1)$
- `T get(int version, int k) const`
  `version` の先頭から 0-indexed で `k` 番目の要素を返す。$O(\log Q)$
- `int size(int version) const`
  `version` の要素数を返す。$O(1)$
- `bool empty(int version) const`
  `version` が空なら `true`。$O(1)$

## 使い方
返されたバージョン番号を次の操作に渡して分岐させる。

```cpp
SkewPersistentQueue<int> q;
int a = q.push(0, 10);
int b = q.push(a, 20);
int c = q.push(a, 30);
int d = q.pop(b);
q.front(d);  // 20
q.get(c, 1); // 30
```

## 実装上の補足
Skew Binary Random-Access List と同様のジャンプポインタを履歴木に持たせ、各節点に定数個のリンクだけで祖先を $O(\log Q)$ で辿る。
`pop` で探索した先頭の次の節点は元のバージョンにキャッシュするため、同じバージョンへの 2 回目以降の `pop` は定数時間になる。
