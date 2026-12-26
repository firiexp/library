---
title: 多点評価(Multipoint Evaluation)
documentation_of: //fps/evaluation/multipoint_evaluation.cpp
---

## 説明
多項式 $f$ の値を mod $998244353$ で複数の点について求める。

## できること
多項式の係数を $K$ 個、評価点を $M$ 個とし、$N=\max(K,M)$ とする。

- `vector<mint> poly::multipoint_eval(const vector<mint>& xs) const`
  各 `xs[i]` での値を入力順に返す。評価点は重複してもよい。$O(N\log^2 N)$
- `MultipointEvaluator evaluator(xs)`
  評価に使う点列を保存する。$O(M)$ 時間・領域
- `vector<mint> evaluator.eval(const poly& f) const`
  保存した `xs` で `f` を評価し、各点の値を入力順に返す。$O(N\log^2 N)$
- `poly evaluator.interpolate(const vector<mint>& ys) const`
  各点で `f(xs[i]) = ys[i]` を満たす次数 $M$ 未満の多項式 `f` を返す。点は互いに異なり、`ys.size()` は `xs.size()` と等しい必要がある。$O(M\log^2 M)$

## 使い方
同じ点列で複数の多項式を評価するときは `MultipointEvaluator evaluator(xs)` を1回作り、各多項式を `evaluator.eval(f)` に渡す。
`eval` と `interpolate` は `const` でも内部のキャッシュを更新するため、同じインスタンスで並行して呼び出さない。

```cpp
poly f = {1, 2, 3};  // 1 + 2x + 3x^2
vector<mint> xs = {0, 1, 2};
auto ys = f.multipoint_eval(xs);  // {1, 6, 17}

MultipointEvaluator evaluator(xs);
auto ys2 = evaluator.eval(f);     // {1, 6, 17}
```

## 実装上の補足
$K \le 64$、$M \le 32$、$KM \le 4096$ のいずれかを満たす場合は Horner 法で評価する。計算量は $O(KM)$。高次側に零係数が続く場合は、それらを除いてからも同じ条件を確かめる。
それ以外では最大 $16$ 点を1つの葉にまとめた積の木を使い、入力サイズに応じて剰余による評価と転置多点評価を使い分ける。転置多点評価では根の多項式の係数を逆順にして冪級数の逆元を求め、各部分木に middle product を適用する。
`MultipointEvaluator` は積の木を必要になった時点で構築し、以後の評価・補間で再利用する。キャッシュの保持領域は $O(M\log M)$。
