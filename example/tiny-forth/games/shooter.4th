( shooter.4th - simple shooting game )
( Ported from tiny-basic/games/shooter.bas. )
( Simplification: tiny-forth has no arrays, so 8 enemies -> 4 enemies and )
( 6 bullets -> 2 bullets. Each entity lives in scalar variables; a generic )
( word processes one entity loaded into scratch cells and stores it back. )
( Gameplay, explosion, 3-second freeze, respawn, scoring, lives rule and )
( colors match the original. Parentheses are the only comment syntax. )

: dig 48 + emit ;                         ( n -- : one decimal digit )
: inum dup 10 / 1 < if dig else 10 /mod inum dig fi ;  ( n -- : integer, no newline )
: at ."\e[" swap inum .";" inum ."H" ;    ( row col -- : cursor move )
: toint 1 /mod nip ;                      ( x -- : truncate toward zero )
: randcol rnd 77 * toint 2 + ;            ( -- column in 2..78 )
: randrow rnd 12 * toint ;                ( -- row in 0..11 )
: white ."\e[97m" ;
: cyan ."\e[96m" ;
: red ."\e[91m" ;
: yellow ."\e[93m" ;

variable gdelay 0.06 gdelay !
variable bdelay 0.125 bdelay !
variable bframes 24 bframes !
variable state                            ( 0 = playing, 1 = exploding )
variable boomx
variable px
variable score
variable lives
variable cool
variable k
variable k3
variable fired
variable hit
variable fr
variable r

( ---- four enemies: x / y / alive ---- )
variable e0x variable e0y variable e0a
variable e1x variable e1y variable e1a
variable e2x variable e2y variable e2a
variable e3x variable e3y variable e3a
( scratch image of one enemy )
variable ex variable ey variable ea

( ---- two bullets: x / y / alive ---- )
variable b0x variable b0y variable b0a
variable b1x variable b1y variable b1a
( scratch image of one bullet )
variable bx variable by variable ba

( explosion scratch: row/col offset, result row/col )
variable ox variable oy variable rr variable cc

: e0load e0x @ ex ! e0y @ ey ! e0a @ ea ! ;
: e0store ex @ e0x ! ey @ e0y ! ea @ e0a ! ;
: e1load e1x @ ex ! e1y @ ey ! e1a @ ea ! ;
: e1store ex @ e1x ! ey @ e1y ! ea @ e1a ! ;
: e2load e2x @ ex ! e2y @ ey ! e2a @ ea ! ;
: e2store ex @ e2x ! ey @ e2y ! ea @ e2a ! ;
: e3load e3x @ ex ! e3y @ ey ! e3a @ ea ! ;
: e3store ex @ e3x ! ey @ e3y ! ea @ e3a ! ;
: b0load b0x @ bx ! b0y @ by ! b0a @ ba ! ;
: b0store bx @ b0x ! by @ b0y ! ba @ b0a ! ;
: b1load b1x @ bx ! b1y @ by ! b1a @ ba ! ;
: b1store bx @ b1x ! by @ b1y ! ba @ b1a ! ;

( enemy falls one row per frame; wraps to a new random column at the top )
: efall
  ea @ 1 = if
    ey @ 1+ ey !
    ey @ 21 > if randcol ex ! 0 ey ! fi
  fi ;

( enemy hits the player on row 20 in the same or an adjacent column )
: ehplayer
  ea @ 1 = if
    hit @ 0 = if
      ey @ 20 = if
        ex @ px @ - dup -2 > if
          dup 2 < if
            1 hit !
            lives @ 1- lives !
            lives @ 0 < if 0 lives ! fi
            1 state !
            px @ boomx !
            randcol ex ! 0 ey !
          fi
        fi
        drop
      fi
    fi
  fi ;

( fire at most one bullet per frame, with a six-frame cooldown )
: bfire
  k @ 32 = if
    fired @ 0 = if
      ba @ 0 = if
        px @ bx ! 19 by ! 1 ba ! 1 fired ! 6 cool !
      fi
    fi
  fi ;

: bmove
  ba @ 1 = if
    by @ 1- by !
    by @ 1 < if 0 ba ! fi
  fi ;

( bullet-enemy hit: same column, row difference within +/-1 )
: bhitenemy
  ba @ 1 = if
    ea @ 1 = if
      bx @ ex @ = if
        by @ ey @ - dup -2 > if
          dup 2 < if
            score @ 10 + score !
            0 ba !
            randcol ex ! 0 ey ! 1 ea !
          fi
        fi
        drop
      fi
    fi
  fi ;

: hud ."\e[1;1H" white ."SCORE=" score @ inum ."  LIVES=" lives @ inum ;
: edraw
  ea @ 1 = if
    ey @ 0 > if
      ey @ 22 < if
        ey @ ex @ at red ."V"
      fi
    fi
  fi ;
: bdraw
  ba @ 1 = if
    by @ bx @ at yellow ."|"
  fi ;
: pdraw 20 px @ at cyan ."A" ;

( eight offsets around the explosion centre: dy dx, dx on top )
: boomoff
  dup 0 = if drop -1 -1 else
  dup 1 = if drop -1 0 else
  dup 2 = if drop -1 1 else
  dup 3 = if drop 0 -1 else
  dup 4 = if drop 0 1 else
  dup 5 = if drop 1 -1 else
  dup 6 = if drop 1 0 else
  drop 1 1
  fi fi fi fi fi fi fi ;
: ech
  r @ 0 = if ."*" else
  r @ 1 = if ."+" else
  r @ 2 = if ."x" else
  ."*"
  fi fi fi ;
: ecol r @ 2 < if yellow else red fi ;

( one frozen explosion frame; fr is the 0-based animation frame )
: boomframe
  clr hud
  e0load edraw
  e1load edraw
  e2load edraw
  e3load edraw
  b0load bdraw
  b1load bdraw
  fr @ 1+ 4 / toint dup 3 > if drop 3 fi r !
  8 0 do
    i boomoff ox ! oy !
    20 oy @ r @ * + rr !
    boomx @ ox @ r @ * + cc !
    rr @ 0 > if
      rr @ 23 < if
        cc @ 0 > if
          cc @ 81 < if
            rr @ cc @ at ecol ech
          fi
        fi
      fi
    fi
  loop
  flush bdelay @ sleep ;

( 24 frames x 0.125 s = 3 seconds )
: explode bframes @ 0 do i fr ! boomframe loop ;

: readkeys
  inkey k !
  k @ 65 = if 97 k ! fi
  k @ 68 = if 100 k ! fi
  k @ 122 = if 32 k ! fi
  k @ 97 = if px @ 2 > if px @ 1- px ! fi fi
  k @ 100 = if px @ 78 < if px @ 1+ px ! fi fi
  k @ 27 = if
    inkey drop
    inkey k3 !
    k3 @ 68 = if px @ 2 > if px @ 1- px ! fi fi
    k3 @ 67 = if px @ 78 < if px @ 1+ px ! fi fi
  fi ;

: frame
  clr
  readkeys
  cool @ 0 > if cool @ 1- cool ! fi
  0 fired !
  b0load bfire b0store
  b1load bfire b1store
  e0load efall e0store
  e1load efall e1store
  e2load efall e2store
  e3load efall e3store
  0 hit !
  e0load ehplayer e0store
  e1load ehplayer e1store
  e2load ehplayer e2store
  e3load ehplayer e3store
  b0load bmove b0store
  b1load bmove b1store
  b0load
  e0load bhitenemy e0store
  e1load bhitenemy e1store
  e2load bhitenemy e2store
  e3load bhitenemy e3store
  b0store
  b1load
  e0load bhitenemy e0store
  e1load bhitenemy e1store
  e2load bhitenemy e2store
  e3load bhitenemy e3store
  b1store
  hud
  e0load edraw
  e1load edraw
  e2load edraw
  e3load edraw
  b0load bdraw
  b1load bdraw
  pdraw
  flush gdelay @ sleep
  state @ 1 = if
    explode
    40 px !
    0 cool !
    0 state !
  fi ;

: init
  40 px ! 0 score ! 3 lives ! 0 cool ! 0 state !
  randcol e0x ! randrow e0y ! 1 e0a !
  randcol e1x ! randrow e1y ! 1 e1a !
  randcol e2x ! randrow e2y ! 1 e2a !
  randcol e3x ! randrow e3y ! 1 e3a !
  0 b0y ! 0 b0a ! 0 b1y ! 0 b1a ! ;

: game
  init
  begin lives @ 0 > while frame repeat
  ."\e[22;1H" white ."GAME OVER  SCORE=" score @ inum ;

game
