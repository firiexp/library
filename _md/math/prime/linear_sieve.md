---
title: 線形篩(Linear Sieve)
documentation_of: //math/prime/linear_sieve.cpp
---

## 説明
線形篩で $n$ 以下の素数列挙と、最小素因数・オイラーの $\varphi$ 関数・メビウス関数の表を前計算する。

## できること
- `LinearSieve sieve(int n, bool need_min_factor = false, bool need_phi = false, bool need_mobius = false)`
  $0$ から $n$ までを前計算する。フラグが `true` の表だけを構築する。$O(n)$
- `vector<int> primes`
  $n$ 以下の素数を昇順で持つ
- `vector<int> min_factor`
  `min_factor[x]` に $x$ の最小素因数を持つ（`need_min_factor = true` のときのみ）。添字 $0$ は $0$、添字 $1$ は $1$
- `vector<int> phi`
  `phi[x]` に $\varphi(x)$ を持つ（`need_phi = true` のときのみ）。添字 $0$ は $0$、添字 $1$ は $1$
- `vector<int> mobius`
  `mobius[x]` に $\mu(x)$ を持つ（`need_mobius = true` のときのみ）。添字 $0$ は $0$、添字 $1$ は $1$
- `bool is_prime(int x) const`
  $2 \le x \le n$ かつ $x$ が素数なら `true`、それ以外は `false`。$O(1)$
- `vector<int> prime_factor(int x) const`
  $1 \le x \le n$ の素因数を重複も含めて昇順で返す（`need_min_factor = true` が必要）。$x = 1$ なら空。$O(\log x)$
- `vector<int> get_min_factor(int n)`
  $0 \le i \le n$ の最小素因数を長さ $n + 1$ の配列で返す。$n \le 0$ なら `{0}`。$O(n)$
- `vector<int> eulerphi_all(int M)`
  $0 \le i < M$ の $\varphi(i)$ を長さ $M$ の配列で返す。$M \le 0$ なら空。$O(M)$
- `vector<int> mobius_all(int M)`
  $0 \le i < M$ の $\mu(i)$ を長さ $M$ の配列で返す。$M \le 0$ なら空。$O(M)$

## 使い方
表を 1 つだけ作る場合は `get_min_factor(n)`、`eulerphi_all(n + 1)`、`mobius_all(n + 1)` を使う。複数の表や素因数分解をまとめて使う場合は `LinearSieve` を直接構築する。

```cpp
LinearSieve sieve(1000000, true, true, true);
auto factors = sieve.prime_factor(360); // {2, 2, 2, 3, 3, 5}
int phi_x = sieve.phi[360];             // 96
int mu_x = sieve.mobius[360];           // 0
```

`prime_factor` の返り値は `divisor.cpp` の `divisor_from_factors` にそのまま渡せる。
