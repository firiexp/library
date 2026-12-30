---
title: 配列内の全ての要素の逆元
documentation_of: //math/modular/batch_inverse.cpp
---

## 説明
modint の配列について、全要素の逆元をまとめて求める。

## できること
- `vector<Mint> batch_inverse(const vector<Mint>& a)`
  各要素の逆元 `a[i].inv()` を入力順に返す。入力が空なら空配列を返す。長さを $N$、法を $p$ として時間 $O(N + \log p)$、出力を除く追加領域 $O(1)$

## 使い方
法が固定の modint と実行時に法を設定する modint のどちらも使える。使う型を別途読み込み、各要素が法と互いに素な配列を渡す。

```cpp
vector<modint<17>> a = {2, 3, 4};
auto inverse = batch_inverse(a);
```

この例では `{9, 6, 13}` を返す。

## 実装上の補足
添字を 8 で割った余りごとに列を分け、累積積を出力用配列に保存する。列ごとの積に対して逆元をまとめて求め、各列を後ろからたどって答えを埋める。
$N > 0$ のとき、`inv()` を 1 回、`*=` を $3(N - 1)$ 回呼ぶ。
