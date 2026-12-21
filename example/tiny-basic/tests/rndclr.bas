rem rnd / clr の動作確認 (インタプリタと BASIC->C コンパイラの双方で動く)
let x = rnd
let y = rnd()
if x >= 0 then
  print "ge0 ok"
else
  print "GE0 BAD"
end if
if x < 1 then
  print "lt1 ok"
else
  print "LT1 BAD"
end if
if y >= 0 then
  print "y ok"
else
  print "Y BAD"
end if
let s = 0
for i = 1 to 1000
  let s = s + rnd
next i
let m = s / 1000
if m > 0.3 then
  print "mean>0.3 ok"
else
  print "MEAN BAD"
end if
if m < 0.7 then
  print "mean<0.7 ok"
else
  print "MEAN BAD"
end if
clr
print "done"
end
