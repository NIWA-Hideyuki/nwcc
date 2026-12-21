rem inkey の動作確認 (キーが押されていなければ -1)
let a = inkey
if a = -1 then
  print "nokey ok"
else
  print "NOKEY BAD ", a
end if
let b = inkey()
if b = -1 then
  print "paren ok"
else
  print "PAREN BAD ", b
end if
let c = inkey + 5
if c = 4 then
  print "expr ok"
else
  print "EXPR BAD ", c
end if
print "done"
end
