---
title: オープンアドレス法のハッシュマップ
documentation_of: //datastructure/container/hash_map.cpp
---

## 説明
キーに対応する値を登録・検索・削除する連想配列。

## できること
$N$ を要素数、$C$ を確保済みのスロット数とする。使用領域は $O(C)$ で、$C$ はこれまでの最大要素数と `reserve` で指定した最大数の大きい方に比例する。
要素数と `reserve` の引数は $2^{31}$ 以下とする。
期待計算量はハッシュ値が一様に分布する場合を示し、キーと値の操作にかかる時間は除く。衝突が集中すると、1個のキーの探索には最悪 $O(N)$、再ハッシュ時の探索には合計で最悪 $O(N^2)$ かかる。

- `HashMap<Key, Val> m`
  空の連想配列を作る。$O(1)$
- `Val& operator[](const Key& key)` / `Val& operator[](Key&& key)`
  値への参照を返す。キーがなければ値を `Val{}` で初期化する。登録済みなら期待 $O(1)$、挿入は償却期待 $O(1)$
- `Val* find(const Key& key)` / `const Val* find(const Key& key) const`
  値へのポインタを返す。キーがなければ `nullptr` を返す。期待 $O(1)$
- `bool contains(const Key& key) const`
  キーが登録されているかを返す。期待 $O(1)$
- `bool erase(const Key& key)`
  キーと値を削除する。削除したら `true`、キーがなければ `false` を返す。期待 $O(1)$
- `void reserve(size_t n)`
  要素数が `n` に達するまで再ハッシュせずに挿入できる容量を確保する。上限を超えたら `std::length_error` を投げる。容量が足りていれば $O(1)$、拡張時は期待 $O(n)$
- `size_t size() const`
  要素数を返す。$O(1)$
- `bool empty() const`
  要素がなければ `true` を返す。$O(1)$
- `void for_each(F&& f)` / `void for_each(F&& f) const`
  登録済みの各要素について `f(key, value)` を1回ずつ呼ぶ。順序は未指定。コールバックの実行時間を除いて $O(N)$
- `void clear()`
  容量を保ったまま全要素を削除する。$O(C)$

## 使い方
`Key` は `==` で比較できる型とする。64 ビット以下の整数型はそのまま使える。それ以外の型では、等しいキーに対して `std::hash<Key>` が同じ値を返す必要がある。
`Val` はデフォルト構築できる型とし、どちらの型も例外を投げずにムーブ構築できるものを使う。

```cpp
HashMap<long long, int> freq;
for (long long x : {10, 30, 10}) ++freq[x];
int count = *freq.find(10);  // 2
```

`for_each` の走査中は要素の追加・削除や容量の変更をしてはならない。
再ハッシュと `clear()` は全要素へのポインタと参照を無効にする。`erase` は削除した要素に加え、空いた位置に移した末尾要素へのポインタと参照も無効にする。

## 実装上の補足
実行時に選んだ奇数を使い、乗算法でハッシュ値を求める。ハッシュ値の一部をまとめて照合し、候補のキーだけを比較する。
キーと値の組は別の配列に詰めて持つため、`for_each` は空きスロットを走査しない。
