---
title: Highest-Label Preflow-Push
documentation_of: //flow/max_flow/hlpp.cpp
---

## 説明
有向グラフの最大流を Highest-Label Preflow-Push（HLPP）で求める。

## できること
頂点数を $V$、辺数を $E$ とする。各頂点の入次数と出次数の和は `int` に収まる必要がある。

- `HLPP<T = long long> mf(n)`
  頂点数 `n` のグラフを作る。$O(V)$
- `void add_edge(int from, int to, T cap)`
  `from` から `to` へ容量 `cap`（非負）の有向辺を追加する。償却 $O(1)$
- `T max_flow(int s, int t)`
  残余グラフで `s` から `t` へ流し、今回増えた流量を返す。`s != t` とし、増分は `T` に収まる必要がある。$O(V + VE + V^2\sqrt{E})$

## 使い方
`T` には 64 ビット以下の整数型を使う。辺を追加したり始点や終点を変えたりして、繰り返し流せる。

```cpp
HLPP<long long> mf(3);
mf.add_edge(0, 1, 5);
mf.add_edge(1, 2, 3);
long long flow = mf.max_flow(0, 2); // 3
mf.add_edge(1, 2, 4);
long long more = mf.max_flow(0, 2); // 2
```

## 実装上の補足
初回に逆辺を各頂点の隣接リストの末尾にまとめる。
高さが最大の余剰頂点から押し出し、逆 BFS で高さを更新する。
ある高さの頂点がなくなると、それより高い頂点からは終点に届かない。
高さごとのリストを使い、該当する頂点だけを探索対象から外す。

終点に届かなかった余剰は、始点が同じなら次回も使う。
始点を変えるときだけ、余剰を前の始点へ戻してから流す。
