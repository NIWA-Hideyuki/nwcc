rem sleep の動作確認 (小数秒 / 変数 / 負数は即戻り)
print "before"
sleep 0.02
print "mid"
let t = 0.03
sleep t
sleep 0
sleep -1
print "after"
end
