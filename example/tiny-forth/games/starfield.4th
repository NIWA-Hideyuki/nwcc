( starfield.4th - parallax starfield )
( Ported from tiny-basic/games/starfield.bas. )
( Simplification: the BASIC original scrolls 120 stars held in three arrays. )
( tiny-forth has no arrays, so 8 stars are kept as scalar triples: )
( sN r = row, sN c = column, sN s = speed. Faster stars are brighter, )
( exactly as in the original: white, cyan, grey. )

: dig 48 + emit ;                        ( n -- : emit one decimal digit )
: two 10 /mod dig dig ;                  ( n -- : emit two decimal digits )
: at ."\e[" swap two .";" two ."H" ;     ( row col -- : move cursor )
: toint 1 /mod nip ;                     ( x -- : truncate toward zero )

: starchar
  rnd 3 * toint
  dup 0 = if drop ."." else
  dup 1 = if drop ."*" else
  drop ."+"
  fi fi ;

( Separate word: keeps drawstar's own if free of any nested if. )
variable ss variable sc variable sr
: starcolor
  ss @ 3 = if ."\e[97m" else
    ss @ 2 = if ."\e[96m" else ."\e[90m" fi
  fi ;

variable s0r variable s1r variable s2r variable s3r
variable s4r variable s5r variable s6r variable s7r
variable s0c variable s1c variable s2c variable s3c
variable s4c variable s5c variable s6c variable s7c
variable s0s variable s1s variable s2s variable s3s
variable s4s variable s5s variable s6s variable s7s

( row col speed -- newrow )
: drawstar
  ss ! sc ! sr !
  sr @ sc @ at
  starcolor
  starchar
  sr @ ss @ + dup 22 > if drop 1 fi ;

( seed: rows 1..21, columns 5..78, speeds 1..3 )
rnd 21 * toint 1+ s0r !   rnd 74 * toint 5 + s0c !   rnd 3 * toint 1+ s0s !
rnd 21 * toint 1+ s1r !   rnd 74 * toint 5 + s1c !   rnd 3 * toint 1+ s1s !
rnd 21 * toint 1+ s2r !   rnd 74 * toint 5 + s2c !   rnd 3 * toint 1+ s2s !
rnd 21 * toint 1+ s3r !   rnd 74 * toint 5 + s3c !   rnd 3 * toint 1+ s3s !
rnd 21 * toint 1+ s4r !   rnd 74 * toint 5 + s4c !   rnd 3 * toint 1+ s4s !
rnd 21 * toint 1+ s5r !   rnd 74 * toint 5 + s5c !   rnd 3 * toint 1+ s5s !
rnd 21 * toint 1+ s6r !   rnd 74 * toint 5 + s6c !   rnd 3 * toint 1+ s6s !
rnd 21 * toint 1+ s7r !   rnd 74 * toint 5 + s7c !   rnd 3 * toint 1+ s7s !

( 60 frames x 0.04s = about 2.4 seconds )
60 0 do
  clr
  s0r @ s0c @ s0s @ drawstar s0r !
  s1r @ s1c @ s1s @ drawstar s1r !
  s2r @ s2c @ s2s @ drawstar s2r !
  s3r @ s3c @ s3s @ drawstar s3r !
  s4r @ s4c @ s4s @ drawstar s4r !
  s5r @ s5c @ s5s @ drawstar s5r !
  s6r @ s6c @ s6s @ drawstar s6r !
  s7r @ s7c @ s7s @ drawstar s7r !
  flush 0.04 sleep
loop
