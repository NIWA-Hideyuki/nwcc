rem games/starfield.bas - 星空スクロール (視差あり)
rem 実行: make run (インタプリタ) / make c (BASIC→C コンパイラ経由)
rem
rem 120 個の星が異なる速度で上から下へ流れる (80 列 x 22 行)。
rem 速い星ほど明るく (白)、遅い星は暗い (グレー) ので奥行きが出る。
rem 座標は print の ; 区切りで数値を渡すため、
rem 数値と文字列を + で連結する機能のないコンパイラでも動く。

dim sy(120)    rem 各星の行
dim sx(120)    rem 各星の列
dim sp(120)    rem 各星の速度 (1..3)
dim c$(3)      rem 星の文字

let c$(0) = "."
let c$(1) = "*"
let c$(2) = "+"

rem 初期化: rnd の小数を for カウンタで整数化する
for i = 0 to 119
  let t = rnd * 21
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let sy(i) = q

  let t = rnd * 79
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let sx(i) = q

  let t = rnd * 3
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let sp(i) = q + 1
next i

for frame = 1 to 120
  clr
  for i = 0 to 119
    let row = sy(i)
    let col = sx(i) + 2
    let ci = rnd * 3
    if row > 0 then
      if sp(i) = 3 then
        print "\e["; row; ";"; col; "H\e[97m"; c$(ci)
      else
        if sp(i) = 2 then
          print "\e["; row; ";"; col; "H\e[96m"; c$(ci)
        else
          print "\e["; row; ";"; col; "H\e[90m"; c$(ci)
        end if
      end if
    end if
    let sy(i) = sy(i) + sp(i)
    if sy(i) > 22 then
      let sy(i) = 0
    end if
  next i
  sleep 0.05
next frame
end
