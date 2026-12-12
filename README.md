# AHC オンサイト準備キット

**当日まず開くのはクイックリファレンスのPDF、編集を始めるのは `ahc.cpp`。** Linux / WSL / Bash、GNU C++17以降、Python 3を想定。Pythonの外部ライブラリは不要。

| ファイル | 用途 |
| --- | --- |
| `AHC_Quick_Reference.pdf` | A4・4ページ。進め方、探索、差分とデバッグ、C++と実行コマンド |
| `ahc.cpp` | 提出1ファイル用。入力・初期解・出力を `main` に書く |
| `PLAYBOOK.md` | 問題タイプ別の解法候補、C++の短い書き方、詰まったときの手順 |
| `batch.py` | 同じ入力で旧版・新版を検証。CSV、最大実行時間、ケースごとのログ |
| `practice/scheduling.cpp` | 日程割り当て。全評価、貪欲、差分、山登り、焼きなましを一つの実装で比較 |
| `practice/tour.cpp` | 巡回順列。最近傍法と、対称距離に対する2-optの例 |
| `practice/beam.cpp` | 盤面。分岐の列挙、ビーム幅、合法手、経路復元の例 |
| `practice/selftest.cpp` | ライブラリ関数と日程割り当ての差分を全評価と照合 |
| `practice/generate.py`, `practice/score.py` | 練習入力の生成と、出力形式・得点の独立検証 |

## 開始前の公開と持ち込み

短期AHCの公式ルールでは、事前に生成AIで作ったコードを使う場合、コンテスト開始前に公開し、提出コードの該当箇所に公開URLを記載する。公式が示す公開方法の例は、過去問への提出とその提出URLの明記。オンサイト固有の案内も確認する。このセットを受け取った時点ではコードは公開されていない。

1. 開始前に公開リポジトリへ、実際に使う `ahc.cpp` を置く。持参するローカル評価スクリプトも使うなら、同じリポジトリに含めておくと作成時点を確認しやすい。
2. 対象ファイルを開き、GitHubなら `y` でコミット固定のファイルURLに切り替える。ログアウト状態でも開けることを確認する。
3. そのURLを作業用コピーの `Published source URL:` 行に記載する。別のファイルからコードをコピーする場合は、その範囲にも対応するURLを付ける。
4. ZIPを展開し、ローカルでPDFとコードが開くことを確認する。紙・個人資料・ローカルツールの扱いはオンサイトの案内に従う。AIチャットとエージェントを閉じて、一度同じ環境で練習する。

公式リンク

- [短期AHC 生成AI利用ルール](https://info.atcoder.jp/entry/short-ahc-llm-rules-ja)
- [HACK TO THE FUTURE 2027 本選（12/12）](https://atcoder.jp/contests/future-contest-2027-final)
- [AtCoder Japan Open Heuristic 2026（12/19）](https://atcoder.jp/contests/ajo2026heuristic-qual)
- [GitHubでファイルの固定URLを取得する方法](https://docs.github.com/ja/repositories/working-with-files/using-files/getting-permanent-links-to-files)
- [練習問題 AtCoder Contest Scheduling](https://atcoder.jp/contests/intro-heuristics/tasks/intro_heuristics_a?lang=ja)

## 開始前に15分あれば

以下はZIPを展開したディレクトリで実行する。 `ahc.cpp` の初期状態はコンパイル可能なひな型。実際の解答は開始後に `main` へ書く。

```bash
g++ -std=c++17 -O2 -Wall -Wextra ahc.cpp -o main
g++ -std=c++17 -O2 -Wall -Wextra practice/selftest.cpp -o selftest
./selftest
g++ -std=c++17 -O2 practice/scheduling.cpp -o sched
python3 practice/generate.py cases --count 8
./sched greedy < cases/0000.txt > out.txt
python3 practice/score.py cases/0000.txt out.txt
python3 batch.py cases --a './sched hill 300 42' --b './sched sa 300 42' \
  --checker 'python3 practice/score.py {in} {out}' --out results
```

時間があれば練習ソースを閉じ、別ファイルで `入力 → 毎日同じ種類を出力 → 現在の1日分だけ見て貪欲 → 全評価で1点変更` の順に自分で書く。コードが動いた段階ごとに保存し、最後に見本の `gain()` と違いを確認する。

## 順列・盤面のミニ練習

巡回順列では、座標から距離表を作って最近傍で並べ、区間反転で短くする。盤面では `S` から数字のマスに進み、同じマスを再訪せずに合計点を上げる。 `#` は通れない。どちらも独立に実行できる。

```bash
g++ -std=c++17 -O2 practice/tour.cpp -o tour
printf '5\n0 0\n3 1\n5 4\n3 6\n0 5\n' | ./tour
g++ -std=c++17 -O2 practice/beam.cpp -o beam
printf '3 4 5\nS391\n2#11\n7809\n' | ./beam
```

手で書くなら、まず `tour` の距離の全評価を別ファイルに書き、次に `beam` の出力を再生して合法手か確かめる。制約を守る処理と改善する処理を独立に作る練習になる。

## 当日の作業用コピー

```bash
cp ahc.cpp main.cpp
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o main && ./main < in.txt > out.txt
```

問題の実行時間制限・言語欄を確認。提出は `main.cpp` だけで完結する。ヘルパーは `ahc::Timer`、`ahc::Rng`、`ahc::Anneal`、`ahc::Best`、`ahc::keep_best`、`ahc::Grid`、`ahc::bfs`、`ahc::dijkstra`、`ahc::Dsu`。使う箇所は `PLAYBOOK.md` とPDFの2〜4ページを参照。

## 当日のビジュアライザ・複数ケース評価

1. 問題ページの配布ツールを展開し、付属手順で入力を1件生成する。Rust版の場合は同梱READMEを見て、先に `cargo build --release` を通す。
2. まず `solver < INPUT > OUTPUT` とチェッカーを手動で1回ずつ実行する。以下の `tools/target/release/vis INPUT OUTPUT` は構成例。実際の引数と出力を確認して差し替える。
3. 固定5ケースで壊れやすい出力と実行時間を確認し、よかった変更だけ別シードにも広げる。比較中は同じ入力、最適化設定、制限時間を使う。

```bash
g++ -std=c++17 -O2 main.cpp -o main && ./main < cases/0000.txt > out.txt
./tools/target/release/vis cases/0000.txt out.txt
python3 batch.py cases --limit 5 --a './baseline' --b './main' \
  --checker './tools/target/release/vis {in} {out}' --out ab01
```

- `--out` には毎回新しいディレクトリを指定。中断したときも、その行までのCSVと各ケースのログが残る。
- デフォルトのチェッカー出力は大文字・小文字を問わず `Score = 123` のような整数1行。別の形式なら `--score-regex` の第1捕捉グループを整数にする。最小化なら `--minimize`。 `--b` を外すと単体評価。
- 表示時間はソルバーのローカル実測最大値。ジャッジの制限時間には余裕を持たせる。公式の相対スコアや順位は、このCSVの算術平均と扱いが異なることがある。
- 練習の `./sched sa 300 42 30000` は最後の引数で試行回数を固定する。差分の挙動を再現しやすい。提出用の調整は固定時間で速度と得点を測る。

## 練習用の式

0始まりで開催日を管理し、番兵を `-1` と `D` に置く。ある種類の隣接開催日が `a,b` のとき、その間の未開催日のペナルティは `c * (b-a) * (b-a-1) / 2`。その種類を `d` に追加すると `c * (d-a) * (b-d)` だけペナルティが減る。削除では同じ量だけ増える。変更前後の満足度の差も足す。探索中は満足度の生値を最大化し、公式スコアの下限処理は出力の検証時に行う。
