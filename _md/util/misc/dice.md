---
title: サイコロ
documentation_of: //util/misc/dice.cpp
---

## 説明
6面にラベルを持つサイコロを回転し、各方向を向いている面のラベルを調べる。

## できること
各操作は $O(1)$。

- `Dice<> die`
  上・前・右・左・後・下の面に順に 1 から 6 を付けたサイコロを作る。
- `Dice<T> die(top, front, right, left, back, bottom)`
  6面のラベルを指定して作る。
- `Dice<> die(top, front)`
  1 から 6 の標準サイコロで上面と前面を指定する。2つの目は異なり、和が 7 でないことが条件。
- `u`, `f`, `r`, `l`, `b`, `d`
  上・前・右・左・後・下の面のラベル。
- `spinl()`, `spinr()`
  上下面を固定し、前面をそれぞれ左面、右面に移す。
- `gof()`, `gob()`, `gol()`, `gor()`
  それぞれ前、後ろ、左、右へ転がす。上面が転がす方向を向く。
- `a == b`
  6面すべてのラベルが一致するかを返す。
- `die.orientations()`
  回転で得られる24通りの向きを `vector<Dice<T>>` で返す（重複除去しない）。

## 使い方
```cpp
Dice die(1, 2);
die.gof();
int top = die.u;  // 5

Dice<string> marked("赤", "青", "白", "緑", "黄", "黒");
auto poses = marked.orientations();
```
