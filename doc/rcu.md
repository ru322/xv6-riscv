# xv6-riscv: RCU（QSBR）解説と実装メモ

この文書は、このリポジトリに追加した最小RCU実装（QSBR: Quiescent State Based Reclamation）の狙い・全体フロー・コードの読み方・使い方例をまとめます。

> **重要**: ここでのRCUは「相互排他ロックの置換」ではありません。
> `sleeplock` の代わりに使うものではなく、主に **「ポインタ差し替え後の安全な解放タイミングを作る」**ための仕組みです。

---

## 1. RCUとは（この実装の範囲）

RCU（Read-Copy-Update）は大雑把に言うと:

- **read-side（読む側）**: ほぼロックレスで高速に参照したい
- **write-side（更新側）**: 新しいデータに差し替えたあと、古いデータの解放を「読者がいなくなるまで」遅延したい

という要求を満たすためのパターンです。

本実装は Linux のフル機能RCUではなく、xv6向けに簡略化した **QSBR型RCU** です。

### QSBRの考え方

QSBRでは「各CPUが *静止状態（quiescent state）* を通過した」ことを観測できれば、
その時点より前に開始していた read-side 区間はすべて終わった、とみなせます。

- 静止状態 = “そのCPUがRCU read-side区間にいないことが確実な場所”

xv6では、例えば `scheduler()` ループは自然な静止状態になりやすいです（プロセスを走らせる前後の確実な地点）。

---

## 2. 今回の実装で管理している状態

### グローバル

- `rcu_global_epoch` : 世代（epoch）
  - `synchronize_rcu()` が呼ばれるたびに1つ進めます。

### CPUごと（per-CPU）

`struct cpu` に2つ追加しています。

- `rcu_depth` : read-side 区間のネスト数
  - `0` なら区間外、`>0` なら区間内
- `rcu_epoch` : そのCPUが最後に静止状態を報告したときに観測した epoch

（補足）

- `rcu_online` : そのCPU（hart）が実際に起動しているか
  - QEMUの `-smp` が `NCPU` より少ない構成だと、起動していないCPUを永遠に待ってしまうため、`synchronize_rcu()` は `rcu_online==1` のCPUだけを待つようにしています。

---

## 3. 実装ファイルとフック箇所

### 実装の本体

- `kernel/rcu.c`
  - `rcu_init()` / `rcu_read_lock()` / `rcu_read_unlock()` / `rcu_quiescent()` / `synchronize_rcu()`

### 宣言

- `kernel/defs.h`
  - 上記関数のプロトタイプ

### 状態の追加

- `kernel/proc.h`
  - `struct cpu` に `rcu_depth` と `rcu_epoch`

### 初期化のフック

- `kernel/main.c`
  - `procinit()` の直後に `rcu_init()`

### 静止状態のフック

- `kernel/proc.c`
  - `scheduler()` ループ内で `rcu_quiescent()`

### ビルド対象

- `Makefile`
  - `kernel/rcu.o` を `OBJS` に追加

---

## 4. APIの動作（コードと対応づけて理解する）

以降は `kernel/rcu.c` の実装に沿って説明します。

### 4.1 `rcu_init()`

- `rcu_lock` を初期化
- `rcu_global_epoch = 1` に設定
- 全CPUに対して
  - `rcu_depth = 0`
  - `rcu_epoch = rcu_global_epoch`

を行います。

**意図**: 起動直後に「全CPUは静止状態を通過済み」とみなせる初期値にしておく。

### 4.2 `rcu_read_lock()` / `rcu_read_unlock()`

- `rcu_read_lock()`
  - `push_off()` で割込みを抑止（最初の実装を簡単にするため）
  - `mycpu()` でCPU構造体を取得
  - `rcu_depth++`
- `rcu_read_unlock()`
  - `rcu_depth--`
  - `pop_off()`

**重要な前提**:

- read-side 区間では **sleep/yield しない**
  - ここを破ると `synchronize_rcu()` が進まない（grace period が終わらない）可能性があります。

**なぜ割込み抑止？**

- xv6の `mycpu()` は「割込み無効前提」で安全にCPU構造体を返す設計です。
- また、最初の段階では read-side の中で予期せぬ割込みやスケジューリングが起きにくい方が理解とデバッグが容易です。

### 4.3 `rcu_quiescent()`

- `push_off()` / `pop_off()` で `mycpu()` を安全に呼べる状態にした上で
- `rcu_depth == 0` のとき
  - `rcu_epoch = rcu_global_epoch` を（Acquire/Releaseな原子操作で）更新

**意味**:

- 「このCPUはread-side区間にいない」かつ「今のglobal epochを観測済み」

という印を残します。

### 4.4 `synchronize_rcu()`（grace period待ち）

1. `rcu_lock` を取って `rcu_global_epoch` をインクリメントし、目標epoch（target）を確定
2. 全CPUについて
   - `rcu_depth == 0`（区間外）
   - `rcu_epoch >= target`（target以降を観測済み）

を満たすまで待機します。

待機ループ中は `yield()` を呼んで実行機会を譲ります。

**制約**:

- `synchronize_rcu()` は待つので、スピンロック保持中に呼ばない（進捗阻害/デッドロック要因）。

---

## 5. 全体フロー（読者/書き手がどう動くか）

### 5.1 読者（read-side）のフロー

1. `rcu_read_lock()`
2. 共有ポインタを読み、指す先のオブジェクトを読む（読み取り専用）
3. `rcu_read_unlock()`

ポイント:

- 読者は **待たない**
- 区間内で **sleep/yieldしない**

### 5.2 書き手（write-side）のフロー（差し替え→遅延解放）

1. （必要なら）更新手順を別ロックで排他
2. 新オブジェクトを用意
3. 共有ポインタを **新オブジェクトへ差し替え**
4. `synchronize_rcu()`
5. 古いオブジェクトを解放

ポイント:

- RCUは相互排他ではないため、**更新手順の排他は別途必要**になることが多い
- RCUが提供する主な価値は **「古い版をいつ解放してよいか」**の決定

### 5.3 `rcu_depth` / `rcu_epoch` の変化（図解）

QSBRでは「各CPUが *read-side区間の外* にいる瞬間（静止状態）を通った」ことを、`rcu_epoch` で記録します。
更新側（`synchronize_rcu()`）は、epochを1つ進めたあとに **全CPUがそのepoch以上を静止状態で観測した** ことを待ちます。

以下は 2CPU（CPU0, CPU1）で、CPU0が更新を行い、CPU1に読者がいるケースの時系列例です。

前提:

- `rcu_quiescent()` は `scheduler()` ループ等から定期的に呼ばれます。
- CPUは起動済み（`rcu_online==1`）とします。

初期状態（例）:

- `rcu_global_epoch = 1`
- CPU0: `depth=0`, `epoch=1`
- CPU1: `depth=0`, `epoch=1`

時系列（例）:

```
time →

CPU1 (reader)           | CPU0 (writer)                     | global / 判定
------------------------+-----------------------------------+---------------------------
depth=0 epoch=1         | depth=0 epoch=1                   | global=1

rcu_read_lock()         |                                   |
  depth: 0 -> 1         |                                   | 読者が入った

(read-sideで参照)       |                                   |

                        | 共有ポインタを new に差し替え      | (ここは更新の排他は別ロック)
                        | synchronize_rcu():                |
                        |   global: 1 -> 2 (target=2)       | grace period開始
                        |   ループで各CPUの状態をチェック   |
                        |                                   | CPU1は depth=1 なので未達

rcu_read_unlock()       |                                   |
  depth: 1 -> 0         |                                   | これだけではまだ未達

(schedulerなどで)       |                                   |
rcu_quiescent():        |                                   |
  depth==0 なので       |                                   |
  epoch: 1 -> 2         |                                   | “静止状態でepoch=2を観測”

                        | synchronize_rcu()の再チェック      | CPU0/CPU1ともに
                        |                                   | depth==0 かつ epoch>=2
                        |                                   | → done, return

                        | 古いオブジェクトを kfree           | 安全に解放できる
```

ポイント（誤解しやすいところ）:

- `rcu_read_unlock()` した瞬間に `rcu_epoch` が自動で進むわけではありません。
  - QSBRでは「read-sideから抜けた」だけでなく、**“静止状態を報告（`rcu_quiescent()`）してepochを観測した”**ことが必要です。
- だから `rcu_quiescent()` を呼ぶ場所（このリポジトリでは `scheduler()`）が重要です。
  - ここが無い/滅多に通らない/読者がsleepして抜けない、などがあると `synchronize_rcu()` が進みません。

---

## 6. 使い方例（コード例）

以下は「read-mostlyなグローバルポインタ」をRCUで守る典型です。

```c
// 例: read-mostlyな設定
struct cfg {
  int value;
};

struct spinlock cfg_lock;
struct cfg *cfgp;

int cfg_read_value(void)
{
  int v;

  rcu_read_lock();
  struct cfg *c = cfgp;   // ここは読み取り専用
  v = c->value;
  rcu_read_unlock();

  return v;
}

void cfg_update_value(int newv)
{
  struct cfg *old;
  struct cfg *new = (struct cfg*)kalloc();
  new->value = newv;

  acquire(&cfg_lock);
  old = cfgp;
  cfgp = new;             // 差し替え
  release(&cfg_lock);

  synchronize_rcu();      // 古いcfgpを参照する読者がいなくなるまで待つ
  kfree(old);
}
```

この例が成立する条件:

- read-sideは `cfgp` と `*cfgp` を読むだけで、sleep/yieldしない
- 更新は差し替え（copy-update）で表現できる

---

## 7. 落とし穴（今回の実装で特に重要）

- **read-side区間でsleep/yieldしない**
  - QSBRは静止状態の通過が鍵なので、read-sideが長くなると grace period が終わりません。
- **`synchronize_rcu()` をスピンロック保持中に呼ばない**
  - 他CPUが静止状態へ進めず、永久待ちになり得ます。
- **RCUは相互排他ではない**
  - 「同時に1人しか入れない」保証はしません（それは `spinlock` / `sleeplock` の役割）。

---

## 8. 動作確認（今回行った確認）

### QEMU起動

```sh
make TOOLPREFIX=riscv64-unknown-elf- qemu
```

### usertests（quick）

`test-xv6.py` を使って自動で実行できます。

```sh
TOOLPREFIX=riscv64-unknown-elf- python3 ./test-xv6.py -q usertests
```

この構成で `ALL TESTS PASSED` を確認済みです。

### rcudemo（RCUを実際に使う最小例）

このリポジトリには、RCUで守るread-mostlyなグローバルポインタを使った最小デモとして `rcudemo` を追加しています。

```sh
$ rcudemo
$ rcudemo 123
$ rcudemo
```

---

## 9. 次にやると理解が深まること

- RCU向きの “read-mostly” 対象（小さなグローバルテーブル等）を1つ作って、
  - read-side APIを実際に使う
  - 更新側で `synchronize_rcu()` の待ちを体験する
- 将来的に
  - `call_rcu()`（コールバックで遅延解放）
  - read-sideの軽量化（割込み抑止を外す/より厳密なメモリ順序の導入）

などへ発展可能です。
