このリポジトリ（C++17 競技プログラミング用ライブラリ）の**高速化第 8 弾**を実施してください。今回は8時間程度取り組むこと
作業前に必ず `AGENTS.md`、`meta/doc_example.md`、`scripts/INFO.md` を読み、リポジトリの規約と検証方針に従ってください。

## 第 7 弾の振り返り（引き継ぐ点・改める点）

第 7 弾では、計算量・領域計算量に踏み込んだ改善（`longest_palindrome_query`, `mst_sensitivity`, `fastkitamasa`, `static_range_mode`, `segbeats`, `multipoint_evaluation` 等）、GCC/Clang
両系での厳密な比較、不都合な案の潔い棄却、コメント無し・新規警告ゼロ・`_md/` 品質が大きく評価された。
第 8 弾ではこの品質を保ちつつ、次の 4 点を明確に改善すること。

1. **計測・証跡の比例原則（過剰なノイズ追跡の禁止）**
   - 0.5% 以下の揺らぎに対して何万回もの多重追試や命令配置ずらし実験を連鎖させない。
   - `.text` または主要関数の命令列が実質同一であると確認できた場合は、1 回の対照実験（または命令照合）で原因を確定して打ち切る。
   - `delivery/` は簡潔・実用的な規模（目安 100 MiB 未満）に抑える。棄却した試作は判断根拠の要約表だけ残し、旧試作の巨大な生ログやアーカイブを丸ごと保管しない。
2. **提出サイズ（64 KiB 制限）の厳守**
   - `snippets/template.cpp` 込みで **60,000 B を警戒ライン、64,000 B を原則上限**とする（問題解答の `main` 余地を必ず確保する）。
   - `fps/core/ntt.cpp` や `wavelet_matrix` 等の大型依存を持つファイルは、原則として展開サイズを純増させない。可能なら `string/automaton/count_words.cpp`（現在 73 KB 超）のような既超過ファイルのスリム化も狙う。
3. **リポジトリ流儀と防御的一貫性**
   - `std::call_once` / `<mutex>` のような他ライブラリと異質な同期機構は導入しない（`const` 内部キャッシュが必要な場合は `MultipointEvaluator` / `FastKitamasa` と同様に `mutable`＋ドキュメント明記で揃える）。標準ヘッダを個別に
   `#include` するファイルでは、自身が使う標準ヘッダを漏れなく書く。
   - `__builtin_prefetch` 等の処理系拡張は `#if defined(__GNUC__) || defined(__clang__)` で必ずガードする。
   - 遅延剰余のバッチ幅は `998244353` 前提の即値（`16` 等）をハードコードせず、必ず `ntt_mod` / `get_mod()` から算出して非既定 mod でのオーバーフローを防ぐ。
4. **実効の薄い微調整コミットの排除**
   - 特定 CPU 拡張の閾値変更だけの小さな改修（第 7 弾の `bitset_count` のような、問題テスト合計が 1.00× 前後でフォールバック経路に微悪化が出る類）は採用しない。

## 第 8 弾の対象選定方針

`master` から新しいローカルブランチ（例: `batch/<YYYYMMDD>-speed8`）を切り、**1 改善 = 1 コミット**で **15〜20 件程度**を目標にまとめる（リモート push・PR 作成・マージは行わない）。

### 優先ターゲット（未着手ライブラリ主体）
第 1〜7 弾で個別改修していないライブラリから、計算量・メモリ配置・アルゴリズム面の改善余地が大きいものを優先する。特に以下は有望候補なので初期調査に含めること：

- **問題テストあり・未着手の高優先候補**
  - `datastructure/wavelet_matrix/weighted_wavelet_matrix.cpp` / `wavelet_matrix.cpp`（第 1〜7 弾未着手。`static_range_sum_with_upper_bound` が 540 ms）
  - `graph/spanning_tree/chu_liu_edmonds.cpp`（ポインタ SkewHeap・再帰 meld の刷新）
  - `graph/shortest_path/generated_shortest_path.cpp`（223 ms）
  - `fps/evaluation/taylor_shift.cpp`（`middle_product` 化等）・`math/combinatorics/factorial.cpp`（`dynamic_mint` の `set_mod`
  整合も壊さないこと）・`many_factorials.cpp`・`stirling_{first,second}_{row,column}.cpp`・`bell_numbers.cpp`・`partition_numbers.cpp`
  - `math/linear_algebra/squarematrix.cpp` / `squarematrix_mint.cpp` / `matrix.cpp`
  - `math/integer/biginteger.cpp`（第 1〜7 弾未着手）
  - `math/integer/stern_brocot_tree.cpp` / `min_of_mod_of_linear.cpp` / `floor_sum.cpp`
  - `datastructure/static_range/sparsetable.cpp` / `datastructure/heap/binaryheap.cpp`
  - `graph/connectivity/twoedgeconnectedcomponents.cpp` / `bridge_tree.cpp` / `lowlink.cpp`
  - `datastructure/range_query_2d/rectangle_add_point_get.cpp` / `point_add_rectangle_sum.cpp`
  - `string/pattern_matching/kmp.cpp` / `string/palindrome/manacher.cpp` / `dp/larsch.cpp` / `dp/digit_dp.cpp`
  - `datastructure/unionfind/undoable_weighted_unionfind.cpp` / `weightedunionfind.cpp`
- **自己テストのみ・未着手の高改善余地候補**
  - `math/linear_algebra/simplex.cpp`（2 次元 `vector` 廃止、ピボット規則改善＋退化時 Bland フォールバック、疎行スキップ）
  - `datastructure/range_statistics/point_set_range_distinct.cpp`（`map<T, set<int>>` 依存の刷新等）
  - `datastructure/cht/slope_trick.cpp`（`eval` キャッシュ・ヒープ操作）
  - `string/automaton/count_words.cpp`（高速化＋展開サイズ 64 KiB 以下への削減）
  - `string/trie/trie.cpp` / `datastructure/range_query_2d/rectangle_add_rectangle_sum.cpp` / `math/prime/segmented_sieve.cpp` / `tree/structure/tree_isomorphism.cpp` / `tree/path/tree_mo.cpp` /
  `geometry/convex/minkowski_sum.cpp`

### 例外枠（1 秒超え残存ボトルネックの再着手：最大 3 件まで）
未着手で十分な成果が出たうえで明確な抜本策がある場合に限り、既存問題テストでまだ **1 秒を超えている** 下記 3 件から最大 3 件まで再着手を許可する：
- `tree/dynamic_tree/link_cut_tree.cpp`（`yosupo_jump_on_tree_link_cut_tree` が ~2.1 秒）
- `math/multiplicative/totient_mobius_sum.cpp`（`yosupo_sum_of_totient` が ~1.7 秒）
- `datastructure/ordered_set/implicit_treap.cpp`（`yosupo_dynamic_sequence_range_affine_range_sum` の `max_02` が ~1.2 秒）

### 対象外（今回は触らない）
- `util/basic/fastio.cpp`・`math/modular/modint_base.cpp`・`fps/core/ntt.cpp` のような影響範囲が 50〜300 テストに及ぶ共通基盤は今回対象外とする（別弾で扱う）。
- `math/modular_equation/` 配下は別枠で対応するため今回対象外とする。

## 実装・検証・成果物要件

- **実装**: C++17、コメント無し、新規警告ゼロ、`-DLOCAL` 時の適切な `assert`、自由関数・定数の `inline` 徹底、`AGENTS.md` と `meta/doc_example.md` に従った `_md/` 更新および `scripts/sync_doc_titles.py` 確認。
- **検証**:
  - `python3 scripts/codex_self_check.py` と影響範囲の全 verify（GCC・Clang 両系）を通過させる。
  - ASan / UBSan / LSan、境界値・独立オラクル照合、空出力ケースの状態検証、必要に応じた 128-bit・SIMD フォールバック検査を行う。
- **性能計測**:
  - GCC・Clang 両系で、CPU 固定・交互実行（ペア比較）により既存問題テスト全入力および自作代表負荷（新シード追試含む）を測る。
  - `.text` 一致組は改善根拠に含めず、悪化ケース・メモリ増減・展開サイズ（単体およびテンプレート込み・問題テスト展開サイズ）を漏れなく報告する。
- **成果物（`delivery/`、コミットには含めない）**:
  - `delivery/REPORT.md`（結論・問題テスト結果・悪化分析・件別効果・計算量/メモリ・提出サイズ・API 変更点・検証一覧を簡潔にまとめる）
  - `delivery/APPENDIX.md`（詳細表と棄却案の簡潔な記録）
  - `delivery/comparisons.html`（単一 HTML 比較画面）
  - `delivery/changes.bundle` と軽量な独立監査スクリプト `delivery/scripts/audit.py` + `delivery/scripts/replay.py`