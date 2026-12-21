( digitalrain.4th - Matrix-style digital rain )
( Ported from tiny-basic/games/digitalrain.bas. )
( Simplification: the BASIC original drives 80 independent columns stored )
( in an array. tiny-forth has only single-cell variables, so this version )
( animates 8 columns held in scalars y0..y7. The white head / green tail )
( and the random 0 1 A F * glyphs are preserved. )

: dig 48 + emit ;                        ( n -- : emit one decimal digit )
: two 10 /mod dig dig ;                  ( n -- : emit two decimal digits )
: at ."\e[" swap two .";" two ."H" ;     ( row col -- : move cursor )
: toint 1 /mod nip ;                     ( x -- : truncate toward zero )

( Random rain glyph. All nested ifs have an else, which this dialect needs. )
: rch
  rnd 5 * toint
  dup 0 = if drop ."0" else
  dup 1 = if drop ."1" else
  dup 2 = if drop ."A" else
  dup 3 = if drop ."F" else
  drop ."*"
  fi fi fi fi ;

( Kept as a separate word so the enclosing if in drawcol has no nested if. )
: headcolor i 0 = if ."\e[97m" else ."\e[32m" fi ;

variable y0 variable y1 variable y2 variable y3
variable y4 variable y5 variable y6 variable y7
variable currow variable curcol variable rr

( row col -- newrow : paint a 7-cell tail, then advance with wrap at 20 )
: drawcol
  curcol ! currow !
  7 0 do
    currow @ i - rr !
    rr @ 0 > if
      rr @ curcol @ at
      headcolor
      rch
    fi
  loop
  currow @ 1+ dup 20 > if drop 0 fi ;

( seed each column with a random starting row in 0..19 )
rnd 20 * toint y0 !
rnd 20 * toint y1 !
rnd 20 * toint y2 !
rnd 20 * toint y3 !
rnd 20 * toint y4 !
rnd 20 * toint y5 !
rnd 20 * toint y6 !
rnd 20 * toint y7 !

( 60 frames x 0.04s = about 2.4 seconds )
60 0 do
  clr
  y0 @ 5  drawcol y0 !
  y1 @ 15 drawcol y1 !
  y2 @ 25 drawcol y2 !
  y3 @ 35 drawcol y3 !
  y4 @ 45 drawcol y4 !
  y5 @ 55 drawcol y5 !
  y6 @ 65 drawcol y6 !
  y7 @ 75 drawcol y7 !
  flush 0.04 sleep
loop
