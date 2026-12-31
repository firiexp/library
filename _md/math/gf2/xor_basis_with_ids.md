---
title: 入力IDの復元付きXOR基底
documentation_of: //math/gf2/xor_basis_with_ids.cpp
---

## 説明
入力値の XOR で指定した値を作れるかを判定し、使った入力の ID を復元する。
`T` は `bool` 以外の 64 ビット以下の整数型とし、符号付き型もビット列として扱う。

## できること
$B$ を整数型 `T` のビット数とする。

- `XorBasisWithIds<T> xb`
  空の基底を作る。時間・保持領域ともに $O(B)$。
- `bool add(T value, int id)`
  独立なら値と ID を基底に加えて `true` を返す。0 など従属な値なら `false` を返す。呼び出すたびに異なる ID を渡す。基底が $B$ 本なら $O(1)$、それ以外は $O(B)$。
- `optional<vector<int>> representation(T value) const`
  XOR が `value` になる入力の ID を追加順に返す。表せなければ `nullopt`、0 なら空列。$O(B)$。
- `int size() const`
  基底の本数を返す。$O(1)$。
- `bool empty() const`
  基底が空なら `true`。$O(1)$。

## 使い方
```cpp
XorBasisWithIds<unsigned long long> xb;
for (int i = 0; i < (int)a.size(); ++i) xb.add(a[i], i);
auto ids = xb.representation(target);
if (ids) {
    for (int id : *ids) use(a[id]);
}
```

## 実装上の補足
独立な入力を高々 $B$ 個選び、どの入力を組み合わせたかをビット列で表す。
消去では残った値の最上位ビットへ直接進み、0 になったら終了する。
復元では立っているビットに対応する ID を作業配列に集め、返す列を一度に作る。
