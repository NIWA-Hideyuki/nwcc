( 条件分岐と begin ループのテスト )
1 if ." yes" fi cr
0 if ." yes" fi cr
0 if ." yes" else ." no" fi cr
1 if ." yes" else ." no" fi cr
1 if 2 if ." both" fi fi cr
: t 0 begin 1 + dup 3 >= until dup . ;
t cr
: u 0 begin dup 4 < while 1 + repeat . ;
u cr
: v 0 begin 1 + dup 2 > if exit fi again ;
v . cr
