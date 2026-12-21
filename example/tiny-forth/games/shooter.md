# shooter.4th — tiny-forth シューティングゲーム

`games/shooter.4th` は、`tiny-basic/games/shooter.bas` を tiny-forth へ移植した
シューティングゲームです。インタプリタだけで動き、BASIC 版と同じルール・
見た目・爆発演出を持ちます。

## 起動方法

`example/tiny-forth` ディレクトリで実行します。

```sh
make                          # 必要ならパーサを再生成してインタプリタをビルド
make -C games shoot           # ゲームを起動 (../tiny-forth shooter.4th)
```

`games/` に入っている場合は直接実行できます。

```sh
cd games
../tiny-forth shooter.4th
```

画面は 80 列 x 22 行の端末を想定しています。ANSI エスケープでカーソルを
直接移動させるため、リダイレクトした出力にも描画内容がそのまま残ります。
キー入力は非ブロックの `inkey` なので、パイプ入力でも 1 フレームに 1 文字ずつ
処理されます。残機が 0 になるまで延々と続くため、自動テストでは `timeout` を
併用してください。

```sh
printf 'zzzzzzzzzzddddaaaa    zzzzzz' | timeout 14 ../tiny-forth shooter.4th > out 2> err
```

## 操作

| キー | 動作 |
|---|---|
| `a` / `A` / 左矢印 (`ESC [ D`) | 自機を左へ移動 |
| `d` / `D` / 右矢印 (`ESC [ C`) | 自機を右へ移動 |
| `space` / `z` | 弾を発射 |

自機は行 20、初期列 40 にあり、列 2〜78 の範囲で動きます。
矢印キーは 3 バイト (`27`, `91`, `67`/`68`) を 1 フレーム内で続けて読み、
2 バイト目を捨てて 3 バイト目で方向を判定します。

端末のキーエコーはインタプリタがファイル実行中ずっと raw モード
(`ICANON`/`ECHO` オフ) にして抑えています。終了時 (通常終了・Ctrl-C) には
元の端末設定へ戻すため、矢印キーを押しても自機の周りに文字は出ません。

## ルール

- 敵 `V` は上から 1 フレームに 1 行ずつ降ります。初期位置と再出現位置は
  ランダムな列 (2〜78) と行 (0〜11) です。
- 下端 (行 21) を通り過ぎても残機は減らず、上 (行 0) へ戻って再出現します。
- 自機 `A` は列方向にしか動きません。弾 `|` は行 19 から 1 行ずつ上へ飛び、
  行 0 を過ぎると消えます。
- 弾と敵の列が一致し、行の差が ±1 以内なら命中です。命中すると 10 点入り、
  敵は上へ戻って再出現します。
- 敵が自機と同じ行 (行 20) で、同じ列または左右隣の列を通ると残機が 1 つ減り、
  その敵は上へ戻ります。2 列以上離れていれば当たりません。
  初期残機は 3 で、1 フレームに失う残機は最大 1 です。
- 被弾すると自機の爆発エフェクトを表示し、3 秒間ゲームを止めます。その後自機を
  中央 (列 40) へ再配置して再開します。残機 0 の被弾でも爆発の後にゲームオーバーです。
- 射撃は連射防止のため 6 フレームのクールダウンがあります。
- フレーム数の上限はありません。残機が尽きた時点でゲームオーバーとなり、
  22 行目に最終スコアを表示します。

表示色は自機がシアン (`\e[96m`)、敵が赤 (`\e[91m`)、弾が黄 (`\e[93m`)、
HUD とゲームオーバーが白 (`\e[97m`) です。

## 単純化について

tiny-forth には配列がありません (`here` / `allot` / `cells` も未実装)。
そのため原本の `dim` 配列をそのまま持つことができず、次のように削減しました。

- 敵: 8 体 → **4 体** (`e0x/e0y/e0a` … `e3x/e3y/e3a`)
- 弾: 6 発 → **2 発** (`b0x/b0y/b0a`, `b1x/b1y/b1a`)

各敵・各弾はスカラ変数の組として保持し、`e0load` のような語で 1 体だけを
作業用セル (`ex/ey/ea` または `bx/by/ba`) へ読み出します。共通の処理語
(`efall` / `ehplayer` / `bhitenemy` / `edraw` など) はこの作業用セルだけを
相手にし、`e0store` のような語で書き戻します。これにより、配列添字の代わりに
呼び出し側で実体を選択しています。

爆発の 8 方向オフセットも配列の代わりに `boomoff` の分岐で求め、
爆発文字 (`* + x *`) は `ech` の分岐で選択します。
ゲーム進行・爆発 (24 フレーム x 0.125 秒 = 3 秒)・再出現・得点・残機規則・
配色は原本どおりです。

## 実装のポイント

- **コメントは `( ... )` のみ**。バックスラッシュでは `undefined word: \` に
  なります。コメント内でさらに `( ... )` を入れ子にすると途中で閉じられるため、
  入れ子の括弧も避けています。
- **数値表示**: `.` は数値の後に改行を出力するため、HUD や座標には使えません。
  `dig` (1 桁) と `inum` (整数を改行なしで出力) を定義し、`SCORE=` / `LIVES=` や
  `ESC[row;colH` をすべて `emit` で組み立てています。
- **座標**: `at ."\e[" swap inum .";" inum ."H"` が行・列の 2 整数を受け取り、
  整数のみの座標列を出力します。小数や指数表記は一切現れません。
- **乱数と整数化**: 整数型がないため `rnd 77 * toint 2 +` (列 2〜78)、
  `rnd 12 * toint` (行 0〜11) としています。`toint 1 /mod nip` は 0 方向への
  切り捨て (`/mod` は剰余・商の順に積み、商が先頭) です。
- **if/else の注意**: この方言は `else` フラグがグローバルなので、else を持つ
  `if` の中に else を持たない `if` を入れると外側の分岐が壊れます。
  判定はすべて `if ... fi` の入れ子、または `starfield.4th` 等と同じ
  `if ... else if ... else ... fi fi` の連鎖 (入れ子側にも必ず else を付ける)
  に限定しています。範囲判定は `dup -2 > if dup 2 < if ... fi fi drop` のように
  比較を 1 つずつ行っています。
- **ループ**: フレームは `begin lives @ 0 > while frame repeat` で回し、
  上限を設けていません。爆発は `bframes @ 0 do ... loop` の 24 フレームです。
- **停止と再配置**: 被弾で `state` が 1 になると、フレーム末尾で `explode` を
  実行し、敵と弾は動かさずに描画だけを 24 回繰り返します。終了後に `px` を 40、
  `cool` と `state` を 0 に戻して再開します。
- **速度調整**: `gdelay` (既定 0.06) を大きくすると遅く、小さくすると速くなります。

## 動作確認

`example/tiny-forth` で次を実行しました (いずれも実際の出力を確認済み)。

```sh
# 1) 回帰テスト (既存 14 件)
make test                     # tiny-forth ディレクトリで実行
# -> 14/14 passed

# 2) ゲーム一式のスモークテスト (shooter を含む)
make -C games check
# -> digitalrain / starfield / fireworks / shooter すべて ok

# 3) 通常プレイ (キー入力をパイプで渡す)
printf 'zzzzzzzzzzddddaaaa    zzzzzz' | \
  timeout 14 ../tiny-forth games/shooter.4th > /tmp/shooter.out 2>/tmp/shooter.err
# -> stderr 空、ESC[2J フレーム 211、整数座標 1369 個 (不正な座標 0)、
#    自機 A / 敵 V / 弾 | が出力、SCORE / LIVES の HUD、行 21 → 行 1 の再出現を確認

# 4) 被弾・爆発 (敵を初期状態で自機の 1 行上に置いた検証用コピー)
python3 -c "
s=open('games/shooter.4th').read()
h=s.replace('randcol e0x ! randrow e0y ! 1 e0a !','40 e0x ! 19 e0y ! 1 e0a !')
open('/tmp/shooter_hit.4th','w').write(h)
open('/tmp/shooter_gameover.4th','w').write(h.replace('0 score ! 3 lives !','0 score ! 1 lives !'))
"
timeout 12 ../tiny-forth /tmp/shooter_hit.4th </dev/null > /tmp/hit.out 2>/tmp/hit.err
# -> stderr 空、LIVES=2 を確認、爆発文字 * + x を 153 個出力、列 40 へ再配置

# 5) 得点 (弾と敵を同じ列に置いた検証用コピー)
python3 -c "
s=open('games/shooter.4th').read()
s=s.replace('randcol e0x ! randrow e0y ! 1 e0a !','40 e0x ! 18 e0y ! 1 e0a !')
s=s.replace('0 b0y ! 0 b0a !','40 b0x ! 19 b0y ! 1 b0a !')
open('/tmp/shooter_score.4th','w').write(s)
"
timeout 8 ../tiny-forth /tmp/shooter_score.4th </dev/null > /tmp/score.out 2>/tmp/score.err
# -> stderr 空、SCORE=10 を確認

# 6) ゲームオーバーと 3 秒停止 (残機 1 の検証用コピー)
/usr/bin/time -f 'elapsed=%e s' timeout 12 \
  ../tiny-forth /tmp/shooter_gameover.4th </dev/null > /tmp/go.out 2>/tmp/go.err
# -> 終了コード 0、GAME OVER  SCORE=0 を出力、elapsed=3.13 s
```

自動チェック (`/tmp/verify_shooter.py`) では上記 1〜6 の内容を 17 項目に分解して
検証し、**17/17 passed** となりました (stderr エラーなし)。

## ファイル

- `games/shooter.4th` — ゲーム本体
- `games/shooter.md` — この文書
- `games/Makefile` — `shoot` ターゲットを追加 (`check` / `clean` にも shooter を含める)
