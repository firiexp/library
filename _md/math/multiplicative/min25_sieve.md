---
title: 乗法的関数の総和(Min_25 篩)
documentation_of: //math/multiplicative/min25_sieve.cpp
---

## 説明
乗法的関数 $f$ の総和 $\sum_{i=1}^N f(i)$（$f(1) = 1$）を求める。素数上の和 $\sum_{p \le x} g(p)$ の計算にも使える。

## できること
表の添字は $0$ と商 $\lfloor N/i \rfloor$ に小さい順に割り当てる。コールバックと `T` の演算は $O(1)$ とする。

- `Min25Sieve<T> sieve(long long N)`
  $0 \le N < \mathrm{INT\_MAX}^2$ に対し、商と $\sqrt{N}$ 以下の素数を列挙する。時間・領域ともに $O(\sqrt{N})$
- `size_t index(long long x)`
  表で $x$（$0$ または商 $\lfloor N/i \rfloor$）に対応する添字を返す。$O(1)$
- `vector<T> prime_sum(prefix)`
  完全乗法的関数 $g$ に対し、各 $x$ での素数和 $\sum_{p \le x} g(p)$ の表を返す。`prefix(long long x)` は $x \ge 1$ に対する $\sum_{i=1}^x g(i)$ を返す関数とする。時間 $O(N^{3/4}/\log N)$、領域 $O(\sqrt{N})$
- `T sum(vector<T> table, power)`
  各 $x$ での $\sum_{p \le x} f(p)$ の表 `table` と、素数 $p$・指数 $e \ge 1$（$p^e \le N$）に対し $f(p^e)$ を返す `power(int p, int e)` から $\sum_{i=1}^N f(i)$ を返す。時間 $O(N^{3/4}/\log N)$、領域 $O(\sqrt{N})$

## 使い方
`T` には加減乗算ができる型（`mint` や `long long` など）を使う。
素数での値 $f(p)$ を完全乗法的関数の線形結合で表し、`prime_sum` の結果から `table` を作って `sum` に渡す。

オイラーの $\varphi$ 関数（$\varphi(p) = p - 1$、$\varphi(p^e) = (p - 1) p^{e-1}$）の例：

```cpp
Min25Sieve<long long> sieve(10);
auto a = sieve.prime_sum([](long long x) { return x * (x + 1) / 2; });
auto b = sieve.prime_sum([](long long x) { return x; });
for (size_t i = 0; i < a.size(); ++i) a[i] -= b[i];
auto power = [](int p, int e) {
    long long v = p - 1;
    while (--e) v *= p;
    return v;
};
auto ans = sieve.sum(a, power); // 32
```
