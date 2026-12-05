---
title: Xor-Shift
documentation_of: //util/basic/xorshift.cpp
---

## 説明
xorshift で32ビット・64ビットの整数乱数を生成する。

## できること
- `xor_shift rng`
  現在時刻を使って初期化する。$O(1)$
- `xor_shift rng(uint64_t seed)`
  指定したシードで初期化する。同じシードで同じ操作をすれば、同じ乱数列を得られる。$O(1)$
- `uint32_t urand()`, `uint32_t operator()()`
  どちらも次の32ビット符号なし整数を返す。`result_type` は `uint32_t`、`min()` は0、`max()` は `UINT32_MAX`。$O(1)$
- `uint64_t urand64()`
  64ビット符号なし整数の乱数を返す。$O(1)$
- `int rand(int n)`
  `0..n` の一様乱数を返す。`n < 0` なら `n..0`。期待 $O(1)$
- `int rand(int a, int b)`
  `a..b` の一様乱数を返す。`a > b` でもよい。期待 $O(1)$
- `long long rand64(long long a, long long b)`
  両端を含む区間 `[a, b]` から一様に整数を返す。`a > b` なら両端を入れ替える。`long long` の全範囲を指定できる。期待 $O(1)$

## 使い方
C++17 の UniformRandomBitGenerator として `std::shuffle` に渡せる。

```cpp
xor_shift rng(42);
std::vector<int> order{0, 1, 2, 3};
std::shuffle(order.begin(), order.end(), rng);
```

## 実装上の補足
`rand` と `rand64` は棄却法を使い、区間の幅で割った余りがどれも同じ回数だけ現れるようにする。
