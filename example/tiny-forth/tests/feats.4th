( tiny-forth の rnd / clr / sleep / \e の動作確認 )
( rnd は値が変わるので範囲チェックだけ行う )
rnd 0 >= . cr
rnd 1 < . cr
." color: \e[31mRED\e[0m" cr
." before clr" cr
clr
." after clr" cr
." before sleep" cr
0.05 sleep
." after sleep" cr
