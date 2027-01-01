---
title: 永続キュー
documentation_of: //datastructure/container/persistent_queue.cpp
---

## 説明
過去の任意のバージョンから末尾追加・先頭削除を分岐できるキュー。更新は元のバージョンを残し、新しいバージョン番号を返す。

## できること
対象バージョンの要素数を $L$ とする。`pop`・`front`・`back` では空でないバージョンを指定する。

- `PersistentQueue<T> q`
  空のバージョン 0 を作る。$O(1)$
- `int push(int version, const T& value)`
  末尾に `value` を追加したバージョンを返す。内部の祖先表の要素数が `int` の上限を超えると `std::length_error` を投げる。追加後の要素数を $L$ として償却 $O(\log L)$
- `int pop(int version)`
  先頭を削除したバージョンを返す。償却 $O(1)$
- `T front(int version) const`
  先頭要素を返す。$O(\log L)$
- `T get(int version, int k) const`
  先頭から 0 始まりで `k` 番目の要素を返す（$0 \le k < L$）。$O(\log L)$
- `T back(int version) const`
  末尾要素を返す。$O(1)$
- `int size(int version) const`
  要素数を返す。$O(1)$
- `bool empty(int version) const`
  空なら `true` を返す。$O(1)$

更新回数を $Q$、各 `push` 直後の要素数を $L_i$ とすると、総領域は $O(Q + \sum_i \log L_i)$。

## 使い方
更新・取得には 0 または以前の更新で得たバージョン番号を渡す。

```cpp
PersistentQueue<int> q;
int a = q.push(0, 10);
int b = q.push(a, 20);  // {10, 20}
int c = q.pop(b);       // {20}
int d = q.push(a, 30);  // {10, 30}
int x = q.get(b, 1);    // 20
```

## 実装上の補足
空のキューから連続して格納した区間は、添字で直接参照する。分岐後は一定間隔で倍増法の祖先表を作り、同じ末尾から分岐したバージョンで共有する。
