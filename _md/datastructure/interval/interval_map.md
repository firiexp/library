---
title: Interval Map
documentation_of: //datastructure/interval/interval_map.cpp
---

## 説明
半開区間 `[0,n)` の値を、同じ値が続く極大区間に分けて管理する。

## できること
長さを $N=n$、保持区間数を $K$、指定範囲と交わる区間数を $C$ とする。

- `IntervalMap<T>(ll n, const T &value)`
  `[0,n)` を `value` で初期化する。時間・領域 $O(1)$。
- `IntervalMap<T>(const vector<T> &values)`
  配列から構築し、隣接する同値要素をまとめる。時間 $O(N)$、保持領域 $O(K)$。
- `T get(ll position) const`
  `position` の値を返す。$O(\log K)$。
- `for_each_interval(ll l, ll r, f) const`
  各保持区間と `[l,r)` の共通部分について、左から順に `f(ll begin, ll end, const T &value)` を呼ぶ。
  `f` の実行を除き $O(\log K+C)$ 時間、追加領域 $O(1)$。
- `assign(ll l, ll r, T value, f)`
  `[l,r)` を `value` にする。代入前に、各区間と `[l,r)` の共通部分について、左から順に `f(ll begin, ll end, const T &old_value)` を呼ぶ。
  旧値が `value` と等しい区間も含めて `f` を $C$ 回呼ぶ。`f` の実行を除き時間 $O(\log K+C)$、追加領域 $O(1)$。
  一定値で初期化した後の $Q$ 回の代入では、`f` を呼ぶ回数は合計 $O(Q)$ 回、`f` の実行を除く総時間は $O(Q\log Q)$。
- `assign(ll l, ll r, T value)`
  `[l,r)` を `value` にする。$O(\log K+C)$。

## 使い方
区間代入に合わせて、配列 `count` に記録した色ごとの要素数を更新する。

```cpp
IntervalMap<int> colors(n, 0);
vector<ll> count(color_count);
count[0] = n;
colors.assign(l, r, color, [&](ll begin, ll end, int old_color) {
    count[old_color] -= end - begin;
});
count[color] += r - l;
```

全区間の列挙には `for_each_interval(0, n, f)` を使う。

## 実装上の補足
配列構築では隣接要素を1回ずつ比較し、各区間の左端を `map` の末尾へ hint 付きで挿入する。
代入では `l` を含む区間から右にたどり、更新後に必要な境界だけを残す。
