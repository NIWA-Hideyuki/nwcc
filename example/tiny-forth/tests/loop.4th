( 計数ループのテスト )
5 0 do i . loop cr
10 0 do i . 2 +loop cr
3 1 do i . loop cr
5 5 ?do i . loop cr
: l 0 5 do i 3 = if leave fi i . loop ;
l cr
: nest
  2 0 do
    2 0 do
      j . i . space
    loop
  loop cr
;
nest
