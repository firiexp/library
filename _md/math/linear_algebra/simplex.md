---
title: 線形計画法(二段階単体法)
documentation_of: //math/linear_algebra/simplex.cpp
---

## 説明
$Ax \le b$、$x \ge 0$ のもとで $c^\top x$ を最大化する。

## できること
制約数を $M$、変数の数を $N$ とする。

- `Simplex::solve(a, b, c, eps = 1e-12L)`
  係数行列 `a` に制約ごとの行、右辺に `b`、目的関数の係数に `c` を渡す。係数の型は `long double`。
  返り値の `status` は `Simplex::Status::optimal`（最適解あり）、`infeasible`（実行可能解なし）、`unbounded`（目的値が上に非有界）のいずれか。`optimal` のとき `value` が最適値、`x` が最適解を表す。
  1回のピボットに $O(MN)$ 時間、領域 $O(MN)$。

## 使い方
等式制約は向きが逆の2本の不等式に分ける。最小化するには目的関数の係数の符号を反転し、返された最適値の符号を戻す。

`eps` は係数や残差をゼロとみなす絶対許容誤差。桁の差が大きい入力は制約や変数をスケーリングしてから使う。浮動小数点数の丸め誤差により、ほぼ従属な制約や境界付近では解や状態が誤ることがある。

## 例
$x+y\le 4$、$x\le 2$、$y\le 3$、$x,y\ge 0$ のもとで $3x+2y$ を最大化する。

```cpp
auto result = Simplex::solve({ {1, 1}, {1, 0}, {0, 1} }, {4, 2, 3}, {3, 2});
if (result.status == Simplex::Status::optimal) {
    auto value = result.value;  // 約 10
    auto x = result.x;          // 約 {2, 2}
}
```

## 実装上の補足
第1段階で実行可能基底を求め、第2段階で最適化する。退化による巡回は Bland 規則で防ぐ。ピボット回数は最悪で指数的になる。
