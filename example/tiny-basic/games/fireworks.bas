rem games/fireworks.bas - 花火・爆発パーティクル (80 列 x 22 行)
rem 実行: make fire (インタプリタ) / make fire-c (BASIC→C コンパイラ経由)
rem
rem 3 発 (各 80 個、計 240 パーティクル) が同時に開き、
rem 開いた形のまま 2 秒間 (17 フレーム x 0.12 = 約 2.04 秒) 静止する。
rem その後 6 フレーム灰色にフェードして次の打ち上げへ。
rem 座標は print の ; 区切りで数値を渡すため、
rem 数値と文字列を + で連結する機能のないコンパイラでも動く。
rem
rem 速度調整: delay を大きくすると遅く、小さくすると速くなる。
let delay = 0.12

rem フェーズの長さ (フレーム数)
let expandN = 5
let holdN = 17
let fadeN = 6
let cycleN = 28

dim px(240)     rem x 座標
dim py(240)     rem y 座標
dim vx(240)     rem x 速度
dim vy(240)     rem y 速度
dim col(240)    rem 色番号 (0..5)
dim cx(3)       rem 花火ごとの爆発中心 x
dim cy(3)       rem 花火ごとの爆発中心 y
dim c$(6)       rem 色エスケープ

let c$(0) = "\e[91m"
let c$(1) = "\e[93m"
let c$(2) = "\e[92m"
let c$(3) = "\e[94m"
let c$(4) = "\e[95m"
let c$(5) = "\e[96m"

rem 速度と色は最初に一度だけ決めて使い回す
for i = 0 to 239
  let t = rnd * 3
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let vx(i) = q - 1

  let t = rnd * 3
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let vy(i) = q - 1

  let t = rnd * 6
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let col(i) = q
next i

let phase = 0
for frame = 1 to 120
  rem 位相 0: 3 発を同時に点火 (中心 x=2..80, y=6..14)
  if phase = 0 then
    for g = 0 to 2
      let t = rnd * 79
      let q = 0
      for z = 0 to t step 1
        let q = z
      next z
      let cx(g) = q + 2

      let t = rnd * 7
      let q = 0
      for z = 0 to t step 1
        let q = z
      next z
      let cy(g) = q + 8
    next g

    for i = 0 to 239
      let g = 0
      if i > 79 then
        let g = 1
      end if
      if i > 159 then
        let g = 2
      end if
      rem 毎回 vy を初期化 (重力の蓄積を防ぐ)
      let t = rnd * 3
      let q = 0
      for z = 0 to t step 1
        let q = z
      next z
      let vy(i) = q - 1
      let px(i) = cx(g)
      let py(i) = cy(g)
    next i
  end if

  rem 展開フェーズ: 粒子を動かして花の形を作る
  if phase <= expandN then
    for i = 0 to 239
      let px(i) = px(i) + vx(i)
      let py(i) = py(i) + vy(i)
    next i
  end if

  clr
  for i = 0 to 239
    let x = px(i)
    let y = py(i)
    if x > 0 then
      if x < 81 then
        if y > 0 then
          if y < 23 then
            if phase > expandN + holdN then
              print "\e["; y; ";"; x; "H\e[90m*"
            else
              print "\e["; y; ";"; x; "H"; c$(col(i)); "*"
            end if
          end if
        end if
      end if
    end if
  next i

  sleep delay
  let phase = phase + 1
  if phase > cycleN then
    let phase = 0
  end if
next frame
end
