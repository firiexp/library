---
title: Highest-Label Preflow-Push
documentation_of: //flow/max_flow/hlpp.cpp
---

## 説明
有向グラフの最大流を Highest-Label Preflow-Push（HLPP）で求める。

## できること
頂点数を $V$、辺数を $E$ とする。

- `HLPP<T> mf(n)`
  頂点数 `n` のグラフを作る。$O(V)$
- `void add_edge(int from, int to, T cap)`
  `from` から `to` へ容量 `cap`（非負）の有向辺を追加する。償却 $O(1)$
- `T max_flow(int s, int t)`
  残余グラフで `s` から `t` へ流し、今回増えた流量を返す。`s != t` とする。$O(V^2\sqrt{E})$

## 使い方
`T` には 64 ビット以下の整数型を使う。

```cpp
HLPP<long long> mf(3);
mf.add_edge(0, 1, 5);
mf.add_edge(1, 2, 3);
long long flow = mf.max_flow(0, 2); // 3
```

## 実装上の補足
高さが最大の余剰頂点から押し出し、ギャップヒューリスティックと逆 BFS による高さの再計算を併用する。
