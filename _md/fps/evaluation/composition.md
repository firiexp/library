---
title: 形式的冪級数の合成と合成逆元
documentation_of: //fps/evaluation/composition.cpp
---

## 説明
形式的冪級数を合成する。

## できること

- `poly composition(const poly& f, const poly& g, int n)`
  $f(g(x)) \bmod x^n$ を返す。 $O(n\log^2 n)$。
- `poly compositional_inverse(const poly& f, int n)`
  $g(0)=0$ かつ $f(g(x)) \equiv g(f(x)) \equiv x \pmod{x^n}$ を満たす $g$ を返す。$f(0)=0$ とし、$n \ge 2$ では $f$ の1次の係数は0でないとする。$O(n\log^2 n)$

## 使い方
```cpp
poly f(vector<mint>{1, 2, 3});
poly g(vector<mint>{0, 1, 1});
poly h = composition(f, g, 4);             // 1 + 2x + 5x^2 + 6x^3
poly inv = compositional_inverse(g, 4);    // x - x^2 + 2x^3
```

