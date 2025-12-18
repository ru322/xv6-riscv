
# RCU実装メモ（xv6-riscv: QSBRベースの骨組み）

詳細な解説（全体フロー、コード例、注意点）は [doc/rcu.md](rcu.md) を参照。

この文書は、xv6-riscv に最小限の RCU（Read-Copy-Update）機構を導入するための「骨組み」を整理する。

ここで扱うのは Linux のフル機能RCUではなく、xv6の性質（強いカーネルプリエンプションが少ない / CPU数が小さい）に合わせた **QSBR（Quiescent State Based Reclamation）型の簡易RCU** とする。

## 目的と非目的

### 目的

- 読み取り側が（基本的に）ブロックせずに共有データを参照できる仕組みを提供する。
- 更新側がポインタ差し替え（copy-update）を行い、古いオブジェクトの解放を「grace period（猶予期間）」後に遅延できるようにする。

### 非目的（この骨組みではやらない）

- `sleeplock` の置換（RCUは相互排他ではないため、直接の置換は意味が変わる）。
- Linuxのような preemptible RCU / priority boosting / Tree RCU 等。
- `call_rcu()` のようなコールバック基盤（最初は `synchronize_rcu()` で待つ方式）。

## 実装モデル（QSBR）

QSBR では「各 CPU が安全な点（quiescent state）を通過した」ことを観測できれば、
更新側は全CPUが quiescent state を通過するのを待ってから古いオブジェクトを解放できる。

必要な状態は以下。

- グローバルの epoch（世代）: `rcu_global_epoch`
- 各CPUの状態:
	- `rcu_depth`: RCU read-side 区間のネスト数（0なら区間外）
	- `rcu_epoch`: quiescent state で観測した epoch

## 提供するAPI（骨組み）

### 初期化

- `void rcu_init(void);`
	- グローバル epoch の初期化。
	- 各CPUの `rcu_depth=0`, `rcu_epoch=rcu_global_epoch` 初期化。

### 読み取り側

- `void rcu_read_lock(void);`
- `void rcu_read_unlock(void);`

読み取り側は、参照が必要な短い区間を囲む。

設計上の前提（重要）:

- 読み取り区間では **sleep/yield しない**。
	- これを破ると、更新側の `synchronize_rcu()` が進まなくなる可能性がある。
- 最初の実装では単純化のため `push_off()/pop_off()` を用いて割り込みを抑止し、
	read-side の実行中に予想外の割込み・スケジューリング介入が起きにくい形にする。
	- 将来的に最適化する場合は、read-side をより軽くする（割込み抑止を外す等）検討余地がある。

### 静止状態の通知

- `void rcu_quiescent(void);`

「このCPUが確実に RCU read-side 区間外（`rcu_depth==0`）にいる」地点で呼ぶ。
呼ばれたら、そのCPUの `rcu_epoch` を最新の `rcu_global_epoch` に更新する。

### 更新側（grace period待ち）

- `void synchronize_rcu(void);`

動作概要:

1. `rcu_global_epoch` をインクリメントし、待つべき目標epoch（target）を確定する。
2. 全CPUについて、以下を満たすまで待つ:
	 - `rcu_depth == 0`（read-side 区間外）
	 - `rcu_epoch >= target`（target以降を観測済み）

待機中は `yield()` などで他CPU/他スレッドに実行機会を譲る。

制約:

- `synchronize_rcu()` は待つ可能性があるため、
	**スピンロック保持中に呼ばない**（デッドロック/進捗阻害の原因）。

## どこにフックするか（最小構成）

QSBRは「各CPUが定期的に quiescent state を報告する」必要がある。
最初は以下のどれか1箇所に入れるだけでも動く。

- `scheduler()` のループ内（毎回のスケジューリングで確実に通る）

追加で進みを良くしたい場合:

- `yield()` 周辺
- ユーザへ戻る直前（トラップ復帰経路）

## データ構造への組み込み（最小差分）

### 追加するファイル

- `kernel/rcu.c`
	- 上記APIの実体。

### 変更するファイル（例）

- `kernel/defs.h`
	- 関数プロトタイプ宣言を追加。
- `kernel/proc.h`
	- `struct cpu` に `rcu_depth` と `rcu_epoch` を追加。
- `kernel/main.c`
	- 起動時に `rcu_init()` を呼ぶ。
- `kernel/proc.c`
	- `scheduler()` などに `rcu_quiescent()` を差し込む。

## 典型的な使い方

RCUの典型は「読み側はポインタを読むだけ、書き側は差し替えて古いものを後で解放」。

### 読み取り側

1. `rcu_read_lock()`
2. 共有ポインタから対象を読む
3. 対象を参照（読み取り専用）
4. `rcu_read_unlock()`

### 書き換え側

1. （必要なら）別ロックで更新手順を排他
2. 新しいオブジェクトを用意してポインタを差し替え
3. `synchronize_rcu()`
4. 古いオブジェクトを解放

注意:

- RCUは相互排他を提供しないため、更新側の排他は別途必要になる。
- RCUは「解放タイミングを遅延できる」仕組みであり、
	複数フィールド更新の一貫性確保などは設計（copy-update化や別同期）で担保する。

## よくある落とし穴

- read-side 区間で sleep すると grace period が進まず、`synchronize_rcu()` が帰らない。
- `synchronize_rcu()` をスピンロック中に呼ぶと、他CPUが進めず待ち続けることがある。
- RCUで守る対象は「読みが多く、更新はポインタ差し替えで表現できる」ものが向いている。

## 実行方法（QEMU）

このリポジトリは以下のコマンドで起動できる（TOOLPREFIXは環境に合わせて指定）。

`make TOOLPREFIX=riscv64-unknown-elf- qemu`

