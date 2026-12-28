---
title: スライド最小値(最大値)
documentation_of: //datastructure/static_range/slidingwindow.cpp
---

## 説明
順に追加する値や配列の区間について、最小値・最大値とその添字を求める。

## できること
比較関数 `f(a, b)` は先に追加した `a` を後から追加した `b` より優先するときに `true` を返す。
最小値には `less<T>`、最大値には `greater<T>` を使う。どちらも同値なら最後に追加した要素を選ぶ。

### 値を順に追加する場合
窓内の要素数の最大値を $W$ とする。必要な領域は $O(W)$。
添字は `int` に収まり、追加するたびに大きくなる必要がある。

- `monotonic_queue<T, F> q(f)`
  空の窓を作る。`F` の既定値は `less<T>`。$O(1)$
- `void push(T value)`
  直前に追加した添字に $1$ を足して `value` を追加する。最初の添字は $0$。償却 $O(1)$
- `void push(int index, T value)`
  添字 `index` で `value` を追加する。償却 $O(1)$
- `void pop()`
  空でない窓から先頭の要素を除く。最悪 $O(W)$、償却 $O(1)$
- `void pop_until(int min_index)`
  添字が `min_index` 未満の要素をすべて除く。最悪 $O(W)$、償却 $O(1)$
- `bool empty() const`
  空なら `true` を返す。$O(1)$
- `const pair<int, T>& front() const`
  空でない窓の最良要素を `(添字, 値)` の組への参照で返す。参照は次の更新まで有効。$O(1)$

### 配列の区間を動かす場合
配列長を $N$ とし、区間を `[l, r)` とする。$N$ は `int` に収まる必要がある。必要な領域は $O(N)$。

- `sliding_window<T, F> sw(v, f)`
  配列 `v` を保持し、区間 `[0, 0)` から始める。$O(N)$
- `void slideR()`
  `v[r]` を加え、`r` を $1$ つ進める。`r < N` で使う。$O(1)$
- `void slideL()`
  空でない区間の左端を $1$ つ進める。最悪 $O(N)$、償却 $O(1)$
- `int get_index() const`
  最良要素の添字を返す。空なら $0$ を返す。$O(1)$
- `T value() const`
  最良値を返す。空なら `0` を `T` に暗黙変換して返し、変換できない場合は `T{}` を返す。どちらも使えない型では空でない区間で呼ぶ。$O(1)$
- `void reset()`
  配列を保持したまま区間を `[0, 0)` に戻す。$O(1)$
- `void set(vector<T> u)`
  配列を長さ $M$ の `u` に置き換え、区間を `[0, 0)` に戻す。$O(N+M)$

## 使い方
直前の $k$ 個の DP 値から最小値を選び、今回のコストを加えて窓に追加する。

```cpp
vector<long long> cost{4, 1, 7};
int k = 2;
monotonic_queue<long long> q;
long long dp = 0;
q.push(dp);
for (int i = 1; i <= int(cost.size()); ++i) {
    q.pop_until(i - k);
    dp = q.front().second + cost[i - 1];  // 順に 4, 1, 8
    q.push(dp);
}
```

配列上の区間を動かす場合は `sliding_window sw(v, less<long long>{});` のように配列と比較関数を渡す。

## 実装上の補足
窓を左右に分け、左側では各接尾辞の最良要素を、右側では全体の最良要素を管理する。
左側を使い切って右側の最良要素も窓を外れたとき、残った要素を右から走査して左側を作り直す。各要素を走査するのは高々 $1$ 回。
