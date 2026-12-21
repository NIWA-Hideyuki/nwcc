rem games/digitalrain.bas - Matrix 風デジタルレイン
rem 実行: make run (インタプリタ) / make c (BASIC→C コンパイラ経由)
rem
rem 80 列の文字が緑の尾を引きながら降る。先頭だけ白く光る。
rem 座標は print の区切りで数値をそのまま渡すため、
rem 数値と文字列を + で連結する機能のないコンパイラでも動く。

dim y(80)      rem 各列の現在行 (整数)
dim c$(5)      rem 降る文字

let c$(0) = "0"
let c$(1) = "1"
let c$(2) = "A"
let c$(3) = "F"
let c$(4) = "*"

rem 初期位置を rnd から作り、for カウンタで整数化する
for i = 0 to 79
  let t = rnd * 20
  let q = 0
  for z = 0 to t step 1
    let q = z
  next z
  let y(i) = q
next i

for frame = 1 to 120
  clr
  for i = 0 to 79
    let col = i + 1
    for k = 0 to 6
      let rr = y(i) - k
      if rr > 0 then
        let ci = rnd * 5
        let ch$ = c$(ci)
        if k = 0 then
          print "\e["; rr; ";"; col; "H\e[97m"; ch$
        else
          print "\e["; rr; ";"; col; "H\e[32m"; ch$
        end if
      end if
    next k
    let y(i) = y(i) + 1
    if y(i) > 20 then
      let y(i) = 0
    end if
  next i
  sleep 0.05
next frame
end
