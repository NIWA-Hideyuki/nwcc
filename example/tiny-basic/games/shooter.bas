rem games/shooter.bas - シンプルなシューティングゲーム (80 列 x 22 行)
rem 実行: make shoot (インタプリタ) / make shoot-c (BASIC→C コンパイラ経由)
rem
rem 自機 A を a / d (または左右矢印) で動かし、space (または z) で弾 | を撃つ。
rem 敵 V は上から降ってくる。弾が当たると 10 点。敵が自機に当たると残機 -1。
rem 自機への当たりは同じ行で、同じ列または左右隣の列でも判定する。
rem 被弾時は自機の爆発を表示して 3 秒間ゲームを止め、自機を中央へ戻して再開する。
rem inkey は非ブロックなので、押されたキーだけを 1 フレームに 1 回読む。
rem 座標は print の ; 区切りで数値を渡す (文字列との + はコンパイラで使えない)。

let delay = 0.06
let boomN = 24         rem 爆発アニメのフレーム数 (24 x 0.125 = 3 秒)
let boomDelay = 0.125
let state = 0          rem 0=プレイ中, 1=爆発中
let boomx = 40         rem 爆発の中心列

dim oy(7)              rem 爆発の上下オフセット
dim ox(7)              rem 爆発の左右オフセット
let oy(0) = -1
let ox(0) = -1
let oy(1) = -1
let ox(1) = 0
let oy(2) = -1
let ox(2) = 1
let oy(3) = 0
let ox(3) = -1
let oy(4) = 0
let ox(4) = 1
let oy(5) = 1
let ox(5) = -1
let oy(6) = 1
let ox(6) = 0
let oy(7) = 1
let ox(7) = 1
dim ec$(3)             rem 爆発の文字
let ec$(0) = "*"
let ec$(1) = "+"
let ec$(2) = "x"
let ec$(3) = "*"

dim ex(8)      rem 敵の列
dim ey(8)      rem 敵の行
dim ea(8)      rem 敵の生存 (0/1)
dim bx(6)      rem 弾の列
dim by(6)      rem 弾の行
dim ba(6)      rem 弾の生存 (0/1)

let px = 40
let score = 0
let lives = 3
let cool = 0

rem 敵の初期配置 (rnd の小数を for カウンタで整数化する)
for j = 0 to 7
  let t = rnd * 77
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let ex(j) = q + 2

  let t = rnd * 12
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let ey(j) = q
  let ea(j) = 1
next j

rem 残機が尽きるまで延々と続ける (フレーム数の上限なし)
while lives > 0
  clr

  rem ---- キー入力 ----
  let k = inkey
  let fired = 0
  if k = 65 then
    let k = 97
  end if
  if k = 68 then
    let k = 100
  end if
  if k = 122 then
    let k = 32
  end if
  if k = 97 then
    if px > 2 then
      let px = px - 1
    end if
  end if
  if k = 100 then
    if px < 78 then
      let px = px + 1
    end if
  end if
  if k = 27 then
    let k2 = inkey
    let k3 = inkey
    rem 矢印: ESC [ C (67) = 右, ESC [ D (68) = 左
    if k3 = 68 then
      if px > 2 then
        let px = px - 1
      end if
    end if
    if k3 = 67 then
      if px < 78 then
        let px = px + 1
      end if
    end if
  end if

  rem ---- 弾の発射 (連射防止あり) ----
  if cool > 0 then
    let cool = cool - 1
  end if
  if k = 32 then
    if cool = 0 then
      for b = 0 to 5
        if ba(b) = 0 then
          if fired = 0 then
            let bx(b) = px
            let by(b) = 19
            let ba(b) = 1
            let fired = 1
            let cool = 6
          end if
        end if
      next b
    end if
  end if

  rem ---- 敵を降らせる ----
  for j = 0 to 7
    if ea(j) = 1 then
      let ey(j) = ey(j) + 1
      if ey(j) > 21 then
        rem 下端を通り過ぎても残機は減らさず、上へ戻すだけ
        let t = rnd * 77
        let q = 0
        for z = 0 to t step 1
          let q = z
        next z
        let ex(j) = q + 2
        let ey(j) = 0
      end if
    end if
  next j

  rem ---- 自機と敵の衝突 (1 フレームに失う残機は最大 1) ----
  let hit = 0
  for j = 0 to 7
    if ea(j) = 1 then
      if hit = 0 then
        if ey(j) = 20 then
          rem 同じ列と左右隣 (差 -1, 0, 1) を当たりにする
          let dx = ex(j) - px
          if dx > -2 then
            if dx < 2 then
              let lives = lives - 1
              let hit = 1
              let state = 1
              let boomx = px
              let t = rnd * 77
              let q = 0
              for z = 0 to t step 1
                let q = z
              next z
              let ex(j) = q + 2
              let ey(j) = 0
            end if
          end if
        end if
      end if
    end if
  next j
  if lives < 0 then
    let lives = 0
  end if

  rem ---- 弾を上へ動かす ----
  for b = 0 to 5
    if ba(b) = 1 then
      let by(b) = by(b) - 1
      if by(b) < 1 then
        let ba(b) = 0
      end if
    end if
  next b

  rem ---- 当たり判定 (行は ±1 の幅で見る) ----
  for b = 0 to 5
    if ba(b) = 1 then
      for j = 0 to 7
        if ea(j) = 1 then
          if bx(b) = ex(j) then
            let dy = by(b) - ey(j)
            if dy > -2 then
              if dy < 2 then
                let ea(j) = 0
                let ba(b) = 0
                let score = score + 10
                let t = rnd * 77
                let q = 0
                for z = 0 to t step 1
                  let q = z
                next z
                let ex(j) = q + 2
                let ey(j) = 0
                let ea(j) = 1
              end if
            end if
          end if
        end if
      next j
    end if
  next b

  rem ---- 描画 ----
  print "\e[1;1H\e[97mSCORE="; score; "  LIVES="; lives
  for j = 0 to 7
    if ea(j) = 1 then
      let row = ey(j)
      if row > 0 then
        if row < 22 then
          print "\e["; row; ";"; ex(j); "H\e[91mV"
        end if
      end if
    end if
  next j
  for b = 0 to 5
    if ba(b) = 1 then
      print "\e["; by(b); ";"; bx(b); "H\e[93m|"
    end if
  next b
  print "\e[20;"; px; "H\e[96mA"

  sleep delay
  if state = 1 then
    rem ---- 自機の爆発: 3 秒間ゲームを止めてから自機を再配置する ----
    for f = 1 to boomN
      clr
      print "\e[1;1H\e[97mSCORE="; score; "  LIVES="; lives
      rem 敵と弾は動かさず、その場に描く
      for j = 0 to 7
        if ea(j) = 1 then
          let row = ey(j)
          if row > 0 then
            if row < 22 then
              print "\e["; row; ";"; ex(j); "H\e[91mV"
            end if
          end if
        end if
      next j
      for b = 0 to 5
        if ba(b) = 1 then
          print "\e["; by(b); ";"; bx(b); "H\e[93m|"
        end if
      next b
      rem 半径 r = floor(f / 4) (0..3)、中心は常に自機の行 20
      let t = f / 4
      let r = 0
      for z = 0 to t step 1
        let r = z
      next z
      if r > 3 then
        let r = 3
      end if
      for k = 0 to 7
        let row = 20 + oy(k) * r
        let col = boomx + ox(k) * r
        if row > 0 then
          if row < 23 then
            if col > 0 then
              if col < 81 then
                if r < 2 then
                  print "\e["; row; ";"; col; "H\e[93m"; ec$(r)
                else
                  print "\e["; row; ";"; col; "H\e[91m"; ec$(r)
                end if
              end if
            end if
          end if
        end if
      next k
      sleep boomDelay
    next f
    let px = 40
    let cool = 0
    let state = 0
  end if
wend

print "\e[22;1H\e[97mGAME OVER  SCORE="; score
end
