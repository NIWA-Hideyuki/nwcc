( ワード定義と再帰のテスト )
: square dup * ;
5 square . cr
: fact dup 1 > if dup 1 - recurse * fi ;
6 fact . cr
10 fact . cr
: fib dup 2 < if exit fi dup 1 - recurse swap 2 - recurse + ;
10 fib . cr
: gcd dup 0 = if drop exit fi swap over mod recurse ;
48 18 gcd . cr
