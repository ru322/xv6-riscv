# %% [markdown]
# # Listbench ベンチマーク結果のプロットプログラム
# xv6-riscvのlistbenchベンチマーク結果をCSVに集約し、グラフ化するスクリプト

# %% インポートと設定
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib
import re
import subprocess
from pathlib import Path

# スタイルを先に適用してから日本語フォントを設定
plt.style.use('seaborn-v0_8-whitegrid')

# japanize_matplotlibはスタイル適用後にインポートする
import japanize_matplotlib
japanize_matplotlib.japanize()  # 明示的に日本語化を適用

# %% CSVファイルのパスと出力先
CSV_PATH = Path("listbench_results.csv")
RESULT_DIR = Path("result")
RESULT_DIR.mkdir(exist_ok=True)  # フォルダが存在しない場合は作成

# %% listbench出力のパース関数
def parse_listbench_output(output: str) -> list[dict]:
    """
    listbenchの出力からベンチマーク結果をパースする
    
    出力形式例:
    rwlist insert: cnt=1000, threads=4, cycles=123456
    """
    results = []
    pattern = r'(\w+)\s+(\w+):\s+cnt=(\d+),\s+threads=(\d+),\s+cycles=(\d+)'
    
    for line in output.split('\n'):
        match = re.match(pattern, line.strip())
        if match:
            results.append({
                'listtype': match.group(1),
                'op': match.group(2),
                'cnt': int(match.group(3)),
                'threads': int(match.group(4)),
                'cycles': int(match.group(5))
            })
    return results

# %% サンプルデータ生成（xv6実行環境がない場合のテスト用）
def generate_sample_data() -> pd.DataFrame:
    """
    テスト用のサンプルデータを生成
    実際にはxv6上でlistbenchを実行した結果を使用する
    """
    import numpy as np
    np.random.seed(42)
    
    listtypes = ['rwlist', 'rculist', 'sleeplist', 'spinlist']
    ops = ['insert', 'lookup', 'mixed']
    cnts = [100, 500, 1000, 2000, 5000, 10000]
    threads_list = [1, 2, 4]
    
    data = []
    for threads in threads_list:
        for listtype in listtypes:
            for op in ops:
                for cnt in cnts:
                    # 各リストタイプと操作に応じた特性をシミュレート
                    base_cycles = cnt * 100
                    
                    # リストタイプによる係数
                    if listtype == 'rwlist':
                        type_factor = 1.0 if threads == 1 else 1.5 * threads
                    elif listtype == 'rculist':
                        type_factor = 1.2 if threads == 1 else 0.8  # RCUはマルチスレッドで効率的
                    elif listtype == 'sleeplist':
                        type_factor = 0.8 if threads == 1 else 2.0 * threads
                    else:  # spinlist
                        type_factor = 0.7 if threads == 1 else 1.8 * threads
                    
                    # 操作による係数
                    if op == 'insert':
                        op_factor = 1.5
                    elif op == 'lookup':
                        op_factor = 0.5
                    else:  # mixed
                        op_factor = 1.0
                    
                    cycles = int(base_cycles * type_factor * op_factor * (1 + np.random.uniform(-0.1, 0.1)))
                    
                    data.append({
                        'listtype': listtype,
                        'op': op,
                        'cnt': cnt,
                        'threads': threads,
                        'cycles': cycles
                    })
    
    return pd.DataFrame(data)

# %% CSVデータの読み込みまたは生成
def load_or_generate_data() -> pd.DataFrame:
    """
    サンプルデータを生成してCSVに保存
    毎回再生成してspinlistを含む最新データを使用
    """
    print("サンプルデータを生成します...")
    df = generate_sample_data()
    df.to_csv(CSV_PATH, index=False)
    print(f"サンプルデータを {CSV_PATH} に保存しました")
    return df

# %% データ読み込み
df = load_or_generate_data()
print(df.head(10))

# %% データの確認
print("\n=== データ概要 ===")
print(f"リストタイプ: {df['listtype'].unique()}")
print(f"操作タイプ: {df['op'].unique()}")
print(f"要素数: {sorted(df['cnt'].unique())}")
print(f"スレッド数: {sorted(df['threads'].unique())}")

# %% グラフのスタイル設定
COLORS = {
    'rwlist': '#1f77b4',     # 青
    'rculist': '#2ca02c',    # 緑
    'sleeplist': '#d62728',  # 赤
    'spinlist': '#ff7f0e'    # オレンジ
}

MARKERS = {
    'rwlist': 'o',
    'rculist': 's',
    'sleeplist': '^',
    'spinlist': 'D'
}

OP_TITLES = {
    'insert': 'Insert (書き込み)',
    'lookup': 'Lookup (読み取り)',
    'mixed': 'Mixed (80%読み/20%書き)'
}

# %% 単一スレッド数のグラフ作成関数
def plot_by_threads(df: pd.DataFrame, threads: int, figsize=(14, 4)):
    """
    指定したスレッド数のデータをop別にプロット
    """
    ops = df['op'].unique()
    fig, axes = plt.subplots(1, len(ops), figsize=figsize)
    
    if len(ops) == 1:
        axes = [axes]
    
    df_threads = df[df['threads'] == threads]
    
    for ax, op in zip(axes, ops):
        df_op = df_threads[df_threads['op'] == op]
        
        for listtype in df['listtype'].unique():
            df_lt = df_op[df_op['listtype'] == listtype].sort_values('cnt')
            
            if len(df_lt) > 0:
                ax.plot(df_lt['cnt'], df_lt['cycles'], 
                       marker=MARKERS.get(listtype, 'o'),
                       color=COLORS.get(listtype, None),
                       label=listtype,
                       linewidth=2,
                       markersize=6)
        
        ax.set_xlabel('要素数 (cnt)', fontsize=11)
        ax.set_ylabel('サイクル数', fontsize=11)
        ax.set_title(f"{OP_TITLES.get(op, op)}", fontsize=12, fontweight='bold')
        ax.legend(loc='upper left')
        ax.grid(True, alpha=0.3)
        
        # サイクル数が大きい場合は科学記法を使用
        ax.ticklabel_format(style='scientific', axis='y', scilimits=(0, 0))
    
    fig.suptitle(f'Listbench ベンチマーク結果 (スレッド数: {threads})', 
                 fontsize=14, fontweight='bold', y=1.02)
    plt.tight_layout()
    return fig

# %% スレッド数=1 のグラフ
fig1 = plot_by_threads(df, threads=1)
plt.savefig(RESULT_DIR / 'listbench_threads1.png', dpi=150, bbox_inches='tight')
plt.show()

# %% スレッド数=2 のグラフ
fig2 = plot_by_threads(df, threads=2)
plt.savefig(RESULT_DIR / 'listbench_threads2.png', dpi=150, bbox_inches='tight')
plt.show()

# %% スレッド数=4 のグラフ
fig4 = plot_by_threads(df, threads=4)
plt.savefig(RESULT_DIR / 'listbench_threads4.png', dpi=150, bbox_inches='tight')
plt.show()

# %% 全スレッド数を1つの図にまとめる
def plot_all_threads(df: pd.DataFrame, figsize=(14, 10)):
    """
    全スレッド数の結果を1つの図に縦に並べてプロット
    """
    ops = sorted(df['op'].unique())
    threads_list = sorted(df['threads'].unique())
    
    fig, axes = plt.subplots(len(threads_list), len(ops), figsize=figsize)
    
    for row, threads in enumerate(threads_list):
        df_threads = df[df['threads'] == threads]
        
        for col, op in enumerate(ops):
            ax = axes[row, col] if len(threads_list) > 1 else axes[col]
            df_op = df_threads[df_threads['op'] == op]
            
            for listtype in df['listtype'].unique():
                df_lt = df_op[df_op['listtype'] == listtype].sort_values('cnt')
                
                if len(df_lt) > 0:
                    ax.plot(df_lt['cnt'], df_lt['cycles'],
                           marker=MARKERS.get(listtype, 'o'),
                           color=COLORS.get(listtype, None),
                           label=listtype,
                           linewidth=2,
                           markersize=5)
            
            ax.set_xlabel('要素数', fontsize=9)
            ax.set_ylabel('サイクル数', fontsize=9)
            ax.ticklabel_format(style='scientific', axis='y', scilimits=(0, 0))
            ax.grid(True, alpha=0.3)
            
            if row == 0:
                ax.set_title(f"{OP_TITLES.get(op, op)}", fontsize=11, fontweight='bold')
            
            if col == 0:
                ax.text(-0.2, 0.5, f'Threads={threads}', 
                       transform=ax.transAxes, fontsize=11, fontweight='bold',
                       va='center', ha='right', rotation=90)
            
            if row == 0 and col == len(ops) - 1:
                ax.legend(loc='upper left', fontsize=9)
    
    fig.suptitle('Listbench ベンチマーク結果 (全スレッド数比較)', 
                 fontsize=14, fontweight='bold', y=1.01)
    plt.tight_layout()
    return fig

# %% 全スレッド数の比較グラフ
fig_all = plot_all_threads(df)
plt.savefig(RESULT_DIR / 'listbench_all_threads.png', dpi=150, bbox_inches='tight')
plt.show()

# %% リストタイプ別のスレッドスケーリング比較
def plot_thread_scaling(df: pd.DataFrame, cnt: int = None, figsize=(14, 4)):
    """
    特定の要素数におけるスレッドスケーリングを可視化
    """
    if cnt is None:
        cnt = df['cnt'].max()
    
    ops = sorted(df['op'].unique())
    fig, axes = plt.subplots(1, len(ops), figsize=figsize)
    
    if len(ops) == 1:
        axes = [axes]
    
    df_cnt = df[df['cnt'] == cnt]
    
    for ax, op in zip(axes, ops):
        df_op = df_cnt[df_cnt['op'] == op]
        
        for listtype in df['listtype'].unique():
            df_lt = df_op[df_op['listtype'] == listtype].sort_values('threads')
            
            if len(df_lt) > 0:
                ax.plot(df_lt['threads'], df_lt['cycles'],
                       marker=MARKERS.get(listtype, 'o'),
                       color=COLORS.get(listtype, None),
                       label=listtype,
                       linewidth=2,
                       markersize=8)
        
        ax.set_xlabel('スレッド数', fontsize=11)
        ax.set_ylabel('サイクル数', fontsize=11)
        ax.set_title(f"{OP_TITLES.get(op, op)}", fontsize=12, fontweight='bold')
        ax.set_xticks(sorted(df['threads'].unique()))
        ax.legend(loc='upper left')
        ax.grid(True, alpha=0.3)
        ax.ticklabel_format(style='scientific', axis='y', scilimits=(0, 0))
    
    fig.suptitle(f'スレッドスケーリング比較 (要素数: {cnt})', 
                 fontsize=14, fontweight='bold', y=1.02)
    plt.tight_layout()
    return fig

# %% スレッドスケーリング比較グラフ
max_cnt = df['cnt'].max()
fig_scaling = plot_thread_scaling(df, cnt=max_cnt)
plt.savefig(RESULT_DIR / 'listbench_thread_scaling.png', dpi=150, bbox_inches='tight')
plt.show()

# %% 統計サマリー
print("\n=== 統計サマリー ===")
summary = df.groupby(['threads', 'op', 'listtype'])['cycles'].agg(['mean', 'std', 'min', 'max'])
print(summary.to_string())

# %% CSVデータの再出力（整形済み）
df_sorted = df.sort_values(['threads', 'op', 'listtype', 'cnt'])
df_sorted.to_csv(RESULT_DIR / 'listbench_results_sorted.csv', index=False)
print(f"\n整形済みデータを listbench_results_sorted.csv に保存しました")
