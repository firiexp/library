# 使いやすさ改善のアイデア・論点メモ

高速化ループ（定量ベンチマークで自律的に回せる改善）とは切り離し、人間と議論しながら設計判断・評価を行うための「使いやすさ改善」のネタ帳。
2026-12-24 時点の `batch/20261224-speed6`（372 ライブラリ・372 `_md/`・6 ガイド・`snippets/`・`scripts/`）を横断調査した所見に基づく。

このメモは確定仕様ではなく、**何を優先し、どこまで一貫性・記述量・安全性を取るか**を話し合うための出発点として使う。

---

## 0. 議論の軸（最初に方針を揃えたい点）

使いやすさ改善はトレードオフが多いため、個別着手の前に次の 4 点のスタンスを決めると判断がブレにくい。

1. **利用形態の比重**: GitHub Pages からの単発コピペ重視か、ローカル clone + 展開ツール併用も前提にするか。
2. **記述量 vs 1 ファイル完結性**: プリセットモノイド等の共通ヘッダを増やしてコンテスト中の記述量を削るか、ファイル単位の独立性を優先するか。
3. **既存 API の整理強度**: `AGENTS.md` は後方互換不要としているが、大規模改名（例: `LazyLinkCutTree` のトレイト変更や `HLD::build`）をまとめて行うか、テーマごとに段階投入するか。
4. **高速化ループとの折り合い**: 速度優先の実装肥大化（例: バンドルサイズ、読解性、`mutable` キャッシュ、`std::abort()`）にどこまで歯止めや基準を設けるか。

---

## 1. 足元のバグ予備軍・即効性が高い引っかかり（Quick Wins）

設計論争が小さく、修正するだけでコンテスト中の事故を直接減らせる項目。

### 1.1 `snippets/template.cpp` と `util/basic/*` の衝突・ドリフト
- **現状**:
  - `snippets/template.cpp` が `chmin(T&, T)` / `chmax(T&, T)`、`ifloor` / `iceil`、`Scanner` / `Printer` (`din`/`dout`) を独自に定義している。
  - そこへ `util/basic/makev.cpp`（`make_v` を使いたいだけ）を貼ると `chmin(T&, const T&)` と**曖昧オーバーロードでコンパイルエラー**になる。`util/basic/ifloor.cpp`・`util/basic/fastio.cpp` も再定義エラーになる。
  - `snippets/template.cpp` の FastIO は `util/basic/fastio.cpp` の手動 minify コピーであり、二重管理で乖離しやすい。
- **改善案**:
  - `make_v` を `chmin`/`chmax` から分離するか、`template.cpp` のインクルードガード（または共通マクロ）で二重定義を防ぐ。
  - `snippets/template.cpp` の FastIO 部分を `util/basic/fastio.cpp` からスクリプト生成・同期チェックできるようにする。

### 1.2 `Scanner` / `Printer` と `modint` の I/O・デバッグの穴
- **現状**:
  - `Scanner` は `read(pair<T, U>&)` に対応しているが、`Printer` に `print(const pair<T, U>&)` がない（`dout.puts(p)` が通らない）。`tuple`・`long double`・`IntPoint` も未対応。
  - `modint` (`math/modular/modint_base.cpp`) と `dynamic_modint` (`math/modular/modint_arbitrary.cpp`) に `ostream& operator<<` / `istream& operator>>` がなく、デバッグ時に `cerr << x` すらコンパイルできない。
- **改善案**:
  - `Printer` に `pair`（必要なら `tuple`・`long double`）を追加。
  - `modint` / `dynamic_modint` に最小限の `operator<<`（必要なら `operator>>`）を追加。

### 1.3 `Factorial<dynamic_mint>` の `set_mod` 変更時キャッシュ破壊
- **現状**:
  - `math/combinatorics/factorial.cpp` の `facts` / `factinv` / `invs` と `prime_mod()` の `static const bool result` が静的に永久キャッシュされ、`dynamic_mint::set_mod()` で mod を切り替えてもリセットされない（マルチテストケースで静かに WA になる）。
- **改善案**:
  - `cached_mod` を保持して `Mint::get_mod() != cached_mod` なら再初期化する（固定 `modint` なら `if constexpr` 等でゼロコスト化可能）。

### 1.4 `-DLOCAL` 時の `assert` 抜けと異常系の一貫性
- **現状**:
  - 公開ライブラリ 359 ファイル中 **131 ファイル（約 36%）に `assert` が 0 件**。コンテスト中に踏みやすい罠が素通りする。
    - `tree/path/hld.cpp`: `build()` 呼び忘れで無限ループ/UB。
    - `datastructure/static_range/sparsetable.cpp`: 空区間 `query(a, a)` で `__builtin_clz(0)` の UB。
    - `tree/dynamic_tree/lazy_link_cut_tree.cpp`: 非連結頂点への `fold(u, v)` / `apply(u, v, f)` が別パスを壊す。
    - `math/modular/modint_arbitrary.cpp`: `set_mod()` 忘れで `v % 0` の SIGFPE。
    - `datastructure/segmenttree/binaryindexedtree.cpp` / `dynamic_segtree.cpp` / `segbeats.cpp` / `persistent_segtree.cpp` / `unionfind.cpp` / `dinic.cpp` / `primaldual.cpp`: 添字・区間・負容量の検査なし。
  - `build()` を要するクラス（`HLD`, `SCC`, `TwoSAT`, `DominatorTree`, `LCA`, `JumpOnTree`, `TreeHash`, `CentroidDecomposition` 等）の大半に `assert(built)` がない。
  - 逆に一部ファイル（`eulerian_trail.cpp`, `dominatortree.cpp`, `primefactor.cpp`, `kth_root_mod.cpp`, `fastio.cpp`）は `-DNDEBUG` でも `std::abort()` / `__builtin_trap()` を呼ぶなど流儀が不統一。
- **改善案**:
  - 「`-DLOCAL` 時は契約違反（範囲外、`build()` 忘れ、空区間、`set_mod()` 忘れ）を必ず `assert` で落とす」基準を策定。
  - `eulerian_trail.cpp` / `dominatortree.cpp` の `std::abort()` は旧テスト側に `<cassert>` を補って `assert` に戻す。

---

## 2. API・トレイト・命名の一貫性（設計議論が中心）

「覚えることを減らす」「似た部品間で迷わない・逆順引数でバグらせない」ための統一案。

### 2.1 Monoid / ActedMonoid / Group トレイトの統一（最優先候補）
- **現状**:
  - 主流（`SegmentTree`, `LazySegmentTree`, `DynamicSegmentTree`, `Persistent*`, `ImplicitTreap`, `SparseTable`, `DisjointSparseTable`, `SWAG`, `LinkCutTree` 等）は `T / L / f(a, b) / g(x, act) / h(old, new) / e() / l()`。
  - **危険な乖離**:
    - `tree/dynamic_tree/lazy_link_cut_tree.cpp` だけ ACL 流儀（`S / F / op / e / mapping(f, x) / composition(new_f, old_f) / id`）で、**`g`/`h` と引数順が完全に逆**。同じ `tree/dynamic_tree/` の `LinkCutTree` は `T/f/e` なので隣同士で矛盾している。
    - `datastructure/ordered_set/packed_avl_sequence.cpp` は `l()` と `L::operator==` 不要（`dirty` フラグ管理）、一方 `LazySegmentTree` は両方必須。
    - `datastructure/segmenttree/dynamic_lazy_segtree.cpp` は `initial(len)` が別途必須。
    - `datastructure/unionfind/weightedunionfind.cpp`・`undoable_weighted_unionfind.cpp` は `G::f` でなく `G::op`。
    - `math/linear_algebra/squarematrix.cpp` が要求する `SemiRing` が `matrix.cpp` にしか定義されていない。
- **論点**:
  - `LazyLinkCutTree` を `T/L/f/g/h/e/l` に揃えるか（あるいは逆に全体を ACL 流儀へ寄せるか — 現状圧倒的多数が `T/L/f/g/h/e/l` なので主流に揃える方が自然）。
  - `LazySegmentTree` でも `L::operator==` を任意化・不要化できるか（性能との兼ね合い）。

### 2.2 木ライブラリのコンストラクタ・`build()`・メソッド名統一
- **現状**:
  - `HeavyLightDecomposition::build(vector<int> roots = {0})` は `int root` を受け取れず `hld.build(root)` がコンパイルエラーになる（`LCA`, `JumpOnTree`, `AuxTree`, `DSUonTree`, `TreeHash` はすべて `build(int root = 0)`）。
  - `HeavyLightDecomposition(const vector<vector<int>>& g)` は自動 `build()` しない（`LCA(adj, root)`, `AuxTree(adj, root)`, `DSUonTree(adj, root)`, `BridgeTree(adj)`, `BlockCutTree(adj)` はすべて自動構築）。
  - 距離メソッドが `distance`（`HLD`, `AuxTree`）と `dist`（`LCA`, `JumpOnTree`, `LinkCutTree`）で分裂。
  - 集約メソッド名が `query` / `all_query`（23/7 件）、`fold` / `all_fold`（8 件）、`all_prod`（`StaticTopTree` のみ 1 件）、`sum`（5 件）で分裂。
- **論点**:
  - `HLD::build(int root = 0)` のオーバーロード追加と `HLD(adj, root = 0)` 自動構築化の是非（既存テストの `HLD(g); hld.build();` は要更新）。
  - `StaticTopTree::all_prod()` を `all_query()` に揃えるか、`query` / `fold` の使い分け基準を明文化するか。

### 2.3 フロー系・順序付き集合系・Mo 系の API 統一とデフォルト型引数
- **現状**:
  - **フロー系**: `Dinic::flow(s, t, lim)` vs `HLPP::max_flow(s, t)`（`lim`/`min_cut`/`get_edge` なし）vs `MaxFlowLowerBound::max_flow` vs `PrimalDual::flow` vs `MinimumCostBFlow::solve`。また `ProjectSelectionProblem` は**利益最大化**（`-INF` 返却 + `get_selected()`）、`MultiProjectSelection` は**費用最小化**（`optional<Result>` 返却）で真逆。
  - **デフォルトテンプレート引数**: `Dinic<T, bool directed>`・`PrimalDual<F, C>`・`MinimumCostBFlow<Flow, Cost>`・`ProjectSelectionProblem<T>`・`WeightedUnionFind<G>` にはデフォルト型引数がない（`MultiProjectSelection<Cost = long long>` や `TopKSum` にはある）。
  - **順序付き集合系**: `insert` vs `add`（`Binarytrie`）、`erase` vs `erase_one`、`order_of_key`/`find_by_order` vs `count_less`/`kth_element`、クラス名の大文字小文字（`Binarytrie`, `sliding_window`, `monotonic_queue`, `xor_shift`）。
  - **Mo 系**: 4 ファイル（`mo`, `rollback_mo`, `mo_with_updates`, `tree_mo`）で 3 通りの呼び出し規約（グローバル `Query` 構造体 / 6 メソッド `State` 構造体 / `pair` 配列）。
- **論点**:
  - `Dinic<T = long long, bool directed = true>` 等のデフォルト引数追加はコストほぼゼロで恩恵が大きい。
  - `ProjectSelectionProblem` と `MultiProjectSelection` の方向性（最大化/最小化）を揃えるべきか、それぞれの典型用途に合わせて現状維持しガイドで橋渡しするか。

### 2.4 失敗時・解なし時の返り値ルールの整理
- **現状**:
  - `AGENTS.md` では「`optional` を一律には採用しない」とあるが、実態は `optional`（28 ファイル）、`pair<bool, T>`（4 ファイル）、`Result{bool exists/ok, ...}`、番兵 `-INF`/`-1`、`bool` + 参照出力引数、空配列が混在し、同じ分野の隣接ファイルでも食い違う（例: `ntt.cpp::mod_sqrt(mint, mint&) -> bool` vs `mod_sqrt.cpp::mod_sqrt(ll, ll) -> ll (-1)`）。
- **論点**:
  - 「返り値の値域に自然な番兵があるか（非負添字→`-1`、非空配列→`{}`）」「解の有効値に全整数があり得るか（重み付き最小化・連立一次方程式・文字番号列→`optional` or `Result`）」といった判断基準を言語化し、不自然なズレ（`pair<bool, T>` や参照出力引数など）を整理するか。

### 2.5 紛らわしい添字・引数・グラフ表現の見直し
- **現状**:
  - `BIT::lower_bound(T x)`（`datastructure/segmenttree/binaryindexedtree.cpp`）だけ **1-indexed** の長さを返す（`add`/`sum` は 0-indexed 半開区間）。
  - `RangeAddRangeSumBIT::add(l, r, a, b)` は $a \cdot i + b$（グローバル添字 $i$）を加算するため、区間先頭基準 $a(i - l) + b$ と誤認しやすい。
  - `graph/`・`tree/` 全体で入力形式が 7 通り以上（`vector<vector<int>>`, `vector<vector<edge<T>>>`, `vector<edge<T>>`, `vector<pair<int, int>>`, `vector<tuple<int, int, T>>`, `KruskalEdge<T>`, `SpanningTreeEdge`, `add_edge` クラス）に分散。
- **論点**:
  - `BIT::lower_bound` の 0-indexed 化や `search_right` 統一の是非。
  - グラフ入力形式の標準セット（重みなしは `vector<vector<int>>` / `add_edge`、重み付きは `edge<T>` か `tuple` か等）を定めるか。

---

## 3. コンテスト中のボイラープレート削減

「毎回 10 行書く定型コード」と「あと 1 メソッドあれば済むのに」を減らすアイデア。

### 3.1 頻出 Monoid / ActedMonoid のプリセットまたは薄いエイリアス
- **現状**:
  - `SegmentTree`・`LazySegmentTree`・`SparseTable`・`HLD` を使うたびに、ガイド（`guides/lazy_segtree_monoids.md`, `guides/hld_recipes.md`）から 6〜15 行のモノイド構造体をコピペ・手書きしている（`RangeSum`, `RangeMin`, `RangeMax`, `RangeAddMin`, `RangeAddSum`, `RangeAssignMin`, `RangeAssignSum`, `RangeAffineSum` 等）。
  - `RangeAddSum` / `RangeAffineSum` では `vector<T>` 初期化で `{a[i], 1}` を詰めるループも毎回必要。
- **改善案（要議論）**:
  - **案 A**: `datastructure/algebra/monoids.cpp`（仮）のような共通プリセットファイルを用意し、`RangeMin<T>`, `RangeAddSum<T>` 等を定義。
  - **案 B**: `SegmentTree` / `LazySegmentTree` 自体、あるいは専用ファイルに薄いエイリアスを置く。
  - **案 C**: ライブラリ本体は増やさず、ガイドのコピー体験・スニペットを強化する。
  - *トレードオフ*: プリセットを増やすとコピペ量・メンテナンス対象が増える一方、コンテスト中の記述ミス（`h(old, new)` の逆転や `len = 1` 忘れ）が激減する。

### 3.2 「あと 1 メソッド」の細かな使い勝手補完
- `SegmentTree`: `add(k, x)`（1点加算/合成。`DynamicSegmentTree` / `PersistentSegmentTree` にはある）
- `DualSegmentTree` / `LinkCutTree` / `LazyLinkCutTree`: `vector<T>` 初期値コンストラクタ
- `LazyLinkCutTree`: `connected`, `lca`, `dist`, `jump`, `parent`（`LinkCutTree` との機能差）
- `BIT` / `RangeAddRangeSumBIT`: `get(k)`・`set(k, x)`・`size()`
- `CoordinateCompression` (`util/basic/coordinate_compression.cpp`): デフォルトコンストラクタ、`add(x)` + `build()`、`operator[]`（現状は `value(i)` のみ）
- `poly` (`fps/core/ntt.cpp`) / `ArbitraryModPoly` (`fps/core/fft.cpp`): `operator/`・`operator%`、`begin()`/`end()`（`din`/`dout` や range-for で `.v` 不要になる）、`initializer_list` コンストラクタ、`ArbitraryModPoly::sqrt()`
- FPS 応用群（`fps/evaluation/*`, `fps/recurrence/*`, `math/combinatorics/*`）の任意 mod / テンプレート `Poly` 対応の可否

### 3.3 `-DLOCAL` 専用デバッグ出力ヘルパ
- **現状**: `snippets/template.cpp` は `-DLOCAL` で `assert` を有効化するが、`vector`・`pair`・`tuple`・`modint`・`IntPoint` をまとめて `cerr` に見やすく出す手段がない。
- **改善案**: `snippets/template.cpp` または `util/basic/debug.cpp` に軽量な `#ifdef LOCAL` デバッグマクロを用意するか議論。

---

## 4. コピペ運用・バンドルサイズ・ローカルワークフロー（高速化ループとの接点）

**第 1〜6 弾の高速化の結果として顕在化しつつある課題**。

### 4.1 バンドル後ソースサイズがジャッジ提出上限（特に Codeforces 64 KB）を超過
- **現状（実測）**:
  - `snippets/template.cpp`（約 8.7 KB）と組み合わせると、すでに Codeforces の **64 KB（65,536 B）制限**を超える・逼迫するライブラリがある。
    - `string/automaton/count_words.cpp`: 単体バンドル **70.3 KB**（+ テンプレで約 **79 KB** → 提出不可）
    - `math/integer/biginteger.cpp`: 単体バンドル **65.2 KB**（+ テンプレで約 **74 KB** → 提出不可）
    - `math/linear_algebra/sparse_matrix_power.cpp` (54.3 KB) / `fps/recurrence/linear_recurrence.cpp` (53.2 KB) / `math/combinatorics/many_factorials.cpp` (52.9 KB): テンプレ込み **61〜63 KB**（解答コードや他ライブラリの併用余地がほぼゼロ）
    - FPS・組合せ系 20 ファイル前後が **41〜50 KB** 帯。
  - 第 6 弾だけでも `nearest_active_vertex.cpp`（51→258 行、5.1 倍）、`subset_sum_counts.cpp`（33→130 行、3.9 倍）、`range_xor_max.cpp`（48→132 行、2.8 倍）のようにコード量が急増している。
- **改善案・論点**:
  - **バンドルサイズ予算 / 警戒ライン**を設けるか（例: テンプレ込み 50 KB 超は特殊ケース分岐・SIMD 展開・依存整理を見直す、あるいは高速化ループの採用基準に「増加行数・バンドルサイズ」の上限を入れる）。
  - 提出用バンドラに**安全な空白/インデント圧縮オプション**を用意して Codeforces 64 KB 制限を実用的に回避するか。
  - `count_words.cpp` 等の肥大化した依存グラフを見直し、不要な機能・巨大定数テーブルの巻き込みを切れるか。

### 4.2 ローカル CLI バンドラ / `#include` 展開ツール
- **現状**:
  - `scripts/` には検証・計測・レビュー用コマンドしかない。ローカルで `#include "datastructure/..."` と書いた解答コードを展開・1 ファイル化する公式コマンドがなく、GitHub Pages から 1 ライブラリずつ `bundled` を手動コピーする運用になっている。
  - 複数ライブラリを 1 つの解答へ貼ると、共通依存（`modint`, `ntt`, `hld` 等）の重複貼り付けや順番調整が発生する。
- **改善案**:
  - `scripts/bundle.py`（または `oj-bundle` ラッパ）を用意し、ローカル解答ファイルの `#include` を重複排除・インクルードガード整理付きで展開し、クリップボード出力やサイズ警告（Codeforces 64 KB 等）を出せるようにする。

### 4.3 グローバル名前空間の汚染と複数ライブラリ併用時の衝突
- **現状**:
  - 汎用名のグローバル定義がユーザーコードや他ライブラリと衝突しやすい: `Query` (`mo.cpp`), `Group` (`weightedunionfind.cpp`), `edge` (`edge.cpp`), `intersect`/`unite`/`complement`/`product` (`dfa.cpp`)。
  - 同名関数が別ファイルで重複定義されている: `diameter`（`geometry.cpp` と `tree/structure/diameter.cpp`）、`convex_hull`/`contains_convex`/`closest_pair`（`geometry.cpp` と整数幾何ファイル群）、`mod_sqrt`（`fps/core/ntt.cpp` と `math/modular_equation/mod_sqrt.cpp` でシグネチャも衝突）。
  - 複数翻訳単位での ODR 違反が残る非 `inline` 関数（`fps/core/ntt.cpp`, `geometry/basic/segment_intersection.cpp` 等）。
- **改善案**:
  - 衝突しやすい汎用型名・関数名にプレフィックスまたは名前空間・クラススコープを付ける。
  - `mod_sqrt` 等の衝突を解消し、残存する非 `inline` 自由関数に `inline` を付与する。

### 4.4 ライブラリ本体の暗黙前提（`ll` / `INF` / `MOD` / `using namespace std;`）
- **現状**:
  - 28 ファイルが `ll`、19 ファイルが `INF`、10 ファイルが `ull`、7 ファイルが `MOD`、6 ファイルが `uint` に暗黙依存し、全ファイルが標準ヘッダと `using namespace std;` を前提とする（`codex_self_check.py` で `#include <...>` を禁止）。
  - `MOD = 998244353` を `1000000007` に変えると NTT 依存ライブラリが `static_assert` で落ち、同一ファイル内で `10^9+7` と NTT（`998244353`）を併用しづらい。
- **論点**:
  - 自分の `snippets/template.cpp` 専用前提を維持するか（記述簡潔さのメリット大）、せめて `MOD` 衝突（`ntt_mint = modint<998244353>` の分離）だけ解消するか。

---

## 5. カタログ整理・発見性・ドキュメント体験

372 ファイル規模になると「存在するのに見つからない」「似たものが複数あってどれを使うか分からない」コストが大きくなる。

### 5.1 実態とずれた配置・重複ファイルの整理
- `tree/centroid/nearest_active_vertex.cpp`: 第 6 弾で重心分解から `StaticTopTree` 実装へ全面置換済みだが、まだ `tree/centroid/` に残っている（`tree/subtree/` 等への移動候補）。
- `tree/structure/diameter_weighted.cpp`: `diameter.cpp`（すでに重み付き対応）を呼ぶだけの 14 行エイリアス。`diameter_from_edges.cpp` と合わせて 3 ファイルに分裂。
- `math/prime/`: 素数列挙の公開ファイルが 4 つ（`get_prime`, `get_prime_wheel`, `get_prime_exact_div`, `linear_sieve`）あり、`get_prime` は `get_prime_wheel` の 4 行ラッパ。
- `datastructure/segmenttree/weighted_range_chmax.cpp`（`rectangle_union_beats.cpp` 専用の `uint32_t` 補助部品）や `math/linear_algebra/squarematrix_mint.cpp`（特殊化）が一般公開ライブラリと同列に並んでいる。
- `snippets/` に古い断片（`jp.cpp`, `treedfs.cpp`, `uniq.cpp`）が残存。

### 5.2 「どれを選ぶか」比較ガイドの拡充
- **現状**: `.competitive-verifier/docs/static/guides/` のガイドは 6 本（`connectivity`, `hld_recipes`, `lazy_segtree_monoids`, `monge_dp`, `persistent_segtree_cursor`, `project_selection_modeling`）。
- **追加候補（重複・選択に迷いやすい領域）**:
  1. 順序付き集合・動的列（`OrderStatisticTree` / `FastSet` / `RadixOrderedSet` / `Binarytrie` / `XorMinSet` / `ImplicitTreap` / `PackedAVLSequence` / `TopKSum`）
  2. セグメント木・静的区間クエリ（18 ファイルの使い分け表）
  3. 2 次元クエリ（7 ファイル）・区間統計（12 ファイル）のオンライン/オフライン・更新可否比較
  4. CHT・凸最適化（`MonotonicCHT` / `DynamicCHT` / `LiChaoTree` / `OnlineLiChaoTree` / `UndoableLiChaoTree` / `SlopeTrick`）
  5. 最短路（9 ファイル）・二部マッチング（6 ファイル: 特に `HopcroftKarp` vs `bipartite_matching_forest`）
  6. 木のパス・LCA（`LCA` / `SchieberVishkinLCA` / `JumpOnTree` / `HLD` / `VertexAddPathSum`）
  7. 幾何（浮動小数点数 `geometry.cpp` 系 vs 整数 `int_point.cpp` 系の対応表）
  8. UnionFind（8 変種）

### 5.3 コード例ゼロのドキュメント補強と検索性向上
- **現状**:
  - 公開ドキュメントのうち **49 本にコード例（コードブロック）がない**（`modint`, `minimum_cost_b_flow`, `xor_basis`, `dynamic_bitset`, `static_bitset`, `general_matching`, `chu_liu_edmonds`, `solve_linear_system`, `crt`, `discrete_logarithm`, `mod_sqrt`, `manacher`, `topological_sort`, `fwht`, `subset_convolution`, `multipoint_evaluation`, `berlekamp_massey` 等）。
  - GitHub Pages の検索（`library-index.js`）はタイトル・パス文字列の一致のみで、別名・略称（`DSU`, `RMQ`, `Fenwick`, `NTT`, `LCA`, `convex` 等）のキーワード検索が効きにくい。
- **改善案**:
  - 利用頻度の高いものから最小使用例を追加。
  - `meta/doc_titles.yml` 等に検索用エイリアス（または別名辞書）を持たせて一覧検索へ反映する。

---

## 6. 使いやすさ改善の進め方・評価方法のアイデア

自律ループではなく人間と対話しながら進める想定に合わせて、次の流れを叩き台とする。

1. **優先テーマを 2〜3 個に絞る**: 全部を同時に触ると差分と認知負荷が大きい。例として「① Quick Wins（衝突・I/O・キャッシュ罠・`assert`）」「② Monoid/木/フローの API 統一」「③ バンドラ＆サイズ上限対策」のようにテーマ単位で区切る。
2. **「コンテスト実戦シナリオ」で評価する**:
   - 変更前後で典型問題（例: Range Affine Range Sum、Vertex Set Path Composite、木上の最短路・連結性、最小費用流＋復元など）の `main()` 記述コードを見比べ、「書く行数」「覚える規約数」「ミスりやすい罠（引数順・`build` 忘れ・添字ずれ）」「貼る総バイト数」で評価する。
3. **決まったルールを設計基準として明文化する**:
   - 合意した規約（トレイト形式、失敗返り値、`-DLOCAL` アサート基準、バンドルサイズ目安）を `AGENTS.md` / `meta/issue_creation_guide.md` にフィードバックすることで、**並行して走る高速化ループが使いやすさを壊さないガードレール**にもなる。
