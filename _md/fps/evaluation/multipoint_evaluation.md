---
title: 多点評価(Multipoint Evaluation)
documentation_of: //fps/evaluation/multipoint_evaluation.cpp
---

## 説明
多項式 $f$ の値を mod $998244353$ で複数の点について求める。

## できること
多項式は $K$ 次、$M$ を評価点数、$N=\max(K,M)$ とする。

- `vector<mint> poly::multipoint_eval(const vector<mint>& xs) const`
  各 `xs[i]` での値を入力順に返す。評価点は重複してもよい。$O(N\log^2 N)$
- `MultipointEvaluator evaluator(xs)`
  評価に使う点列を保存する。$O(M)$ 時間・領域
- `vector<mint> evaluator.eval(const poly& f) const`
  保存した `xs` で `f` を評価し、各点の値を入力順に返す。$O(N\log^2 N)$
- `poly evaluator.interpolate(const vector<mint>& ys)`
  保存した `xs` で値が `ys[i]` となる次数 $M$ 未満の多項式を返す。点は相異なり、`ys.size()` は `xs.size()` と等しい必要がある。$O(M\log^2 M)$

## 使い方
同じ点列で複数の多項式を評価するときは `MultipointEvaluator evaluator(xs)` を1回作り、各多項式を `evaluator.eval(f)` に渡す。
同じ点列で補間も行う場合は `fps/evaluation/polynomial_interpolation.cpp` を読み込む。

## 実装上の補足
$\min(K,M)\le 16$ または $KM\le 4096$ なら、積の木を作らず Horner 法で評価する。この場合の計算量は $O(KM)$。
積の木を使う場合は入力サイズに応じて剰余による評価と転置多点評価を使い分ける。転置多点評価では、根の多項式の係数を逆順にして冪級数の逆元を求め、各部分木に middle product を適用する。
`MultipointEvaluator` は必要になった時点で積の木を構築し、以後の評価・補間で再利用する。キャッシュの保持領域は $O(M\log M)$。
