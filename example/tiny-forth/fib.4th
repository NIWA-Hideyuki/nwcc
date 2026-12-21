( フィボナッチのサンプル )
: fib
  dup 2 < if exit fi
  dup 1 - recurse
  swap 2 - recurse
  +
;
10 fib . cr
20 fib . cr
