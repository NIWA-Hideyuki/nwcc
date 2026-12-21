( fireworks.4th - burst particles )
( Ported from tiny-basic/games/fireworks.bas. )
( Simplification: the BASIC original animates 3 bursts x 80 particles. )
( held in five arrays. tiny-forth has no arrays, so this uses 3 bursts x 8 )
( particles. Per-particle velocity and color are derived from the particle )
( index instead of being stored; only the three burst centers are scalars. )
( The expand / hold / fade phase cycle of the original is preserved. )

: dig 48 + emit ;                        ( n -- : emit one decimal digit )
: two 10 /mod dig dig ;                  ( n -- : emit two decimal digits )
: at ."\e[" swap two .";" two ."H" ;     ( row col -- : move cursor )
: toint 1 /mod nip ;                     ( x -- : truncate toward zero )

( i -- dx dy : eight directions around a small circle )
: bvel
  dup 0 = if drop 0 3 else
  dup 1 = if drop 2 2 else
  dup 2 = if drop 3 0 else
  dup 3 = if drop 2 -2 else
  dup 4 = if drop 0 -3 else
  dup 5 = if drop -2 -2 else
  dup 6 = if drop -3 0 else
  drop -2 2
  fi fi fi fi fi fi fi ;

variable phase
variable cx0 variable cx1 variable cx2
variable cy0 variable cy1 variable cy2
variable dxv variable dyv variable stepsv
variable cxv variable cyv variable xv variable yv

( burst centre of the outer do-loop group -- j is the group index )
: gx j 0 = if cx0 @ else j 1 = if cx1 @ else cx2 @ fi fi ;
: gy j 0 = if cy0 @ else j 1 = if cy1 @ else cy2 @ fi fi ;

( idx -- : colour, grey once the hold phase is over )
: fcolor
  phase @ 22 > if drop ."\e[90m" else
    dup 6 mod 0 = if drop ."\e[91m" else
    dup 6 mod 1 = if drop ."\e[93m" else
    dup 6 mod 2 = if drop ."\e[92m" else
    dup 6 mod 3 = if drop ."\e[94m" else
    dup 6 mod 4 = if drop ."\e[95m" else
    drop ."\e[96m"
    fi fi fi fi fi
  fi ;

( 40 frames x 0.06s = about 2.4 seconds, one full 28-frame cycle )
40 0 do
  phase @ 0 = if
    rnd 68 * toint 5 + cx0 !   rnd 8 * toint 6 + cy0 !
    rnd 68 * toint 5 + cx1 !   rnd 8 * toint 6 + cy1 !
    rnd 68 * toint 5 + cx2 !   rnd 8 * toint 6 + cy2 !
  fi
  clr
  3 0 do
    8 0 do
      i bvel dyv ! dxv !
      phase @ 5 min stepsv !
      j gy cyv !
      j gx cxv !
      cyv @ dyv @ stepsv @ * + yv !
      cxv @ dxv @ stepsv @ * + xv !
      xv @ 1 > if xv @ 80 < if yv @ 1 > if yv @ 22 < if
        yv @ xv @ at
        i fcolor
        ."*"
      fi fi fi fi
    loop
  loop
  flush 0.06 sleep
  phase @ 1+ dup 28 > if drop 0 fi phase !
loop
