---
title: 部分和を作る添字列の復元
documentation_of: //dp/subset_sum_restore.cpp
---

## 説明
非負整数列から和が目標値になる部分集合を 1 つ選び、その添字列を返す。

## できること
`weights` の長さを $N$、目標値 `target` を $T$ とする。$N$ は `int` に収まり、各重みと $T$ は非負とする。
$T$ 以下の重みの総和を $S$、ワード幅を $w = 64$ とする。

- `optional<vector<int>> subset_sum_restore(const vector<int>& weights, int target)`
  和が $T$ になる相異なる添字を昇順で返す。解がなければ `nullopt` を返す。時間 $O(N+T+\min(N,\sqrt S)T/w)$、領域 $O(T)$

## 使い方
```cpp
vector<int> weights = {3, 5, 3};
auto ids = subset_sum_restore(weights, 6);     // {0, 2}
auto missing = subset_sum_restore(weights, 4); // nullopt
```

## 実装上の補足
同じ正の重み $a$ が 3 個あれば、1 個を残して 2 個を重み $2a$ にまとめる。選べる和は $0,a,2a,3a$ のままである。
最初の 1 個はすぐに bitset DP に加え、次の 1 個は繰り上げに備えて保留する。$2a>T$ なら 1 個だけ使えばよい。

$T$ 以下の重みの累計が $T$ に達したところで入力を区切り、以降は累計が前回の 2 倍に達するたびに区切る。各区間の末尾で保留分を DP に加える。
1 区間で DP に加える同じ重みは高々 2 個である。区間内の重みの総和を $s$ とすると、DP に加える重みが $k$ 種類あれば $k(k+1)/2 \le s$ となる。
累計が倍増するので、全区間での更新回数は $O(\sqrt S)$ であり、元の要素数も超えない。

初めて到達した和に、そのとき加えた重みを記録する。復元時は同じ重みの未使用の要素を優先し、足りない分だけ半分の重み 2 個に戻す。
同じ重みを作る組は互いに交換できるため、繰り上げの履歴を保存する必要はない。
