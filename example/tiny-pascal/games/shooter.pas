/* shooter.pas - シューティングゲーム (Tiny Pascal port)
 * tiny-basic の games/shooter.bas を、配列を持つ Tiny Pascal へ 1:1 に移植したもの。
 * 敵 ex/ey/ea[1..8]、弾 bx/by/ba[1..6]、爆発方向 oy/ox[1..8] を使う。
 * 自機 a/d (または A/D・左右矢印) で移動、space (または z) で射撃。
 * 命中 10 点。自機への被弾で 24 フレーム x 0.125 秒 = 3 秒の爆発停止後、
 * 自機を列 40 へ戻して再開。残機 0 でゲームオーバー、フレーム上限なし。
 * ANSI 座標は write() の 1 引数呼び出しで組み立てる。 */
program shooter;
var ex: array[1..8] of integer;
    ey: array[1..8] of integer;
    ea: array[1..8] of integer;
    bx: array[1..6] of integer;
    by: array[1..6] of integer;
    ba: array[1..6] of integer;
    oy: array[1..8] of integer;
    ox: array[1..8] of integer;
    px, score, lives, cool, state, boomx: integer;
    k, k2, k3, fired, hit, j, b, f, r, t, i: integer;
    row, col, dx, dy: integer;
begin
  oy[1] := -1; ox[1] := -1;
  oy[2] := -1; ox[2] := 0;
  oy[3] := -1; ox[3] := 1;
  oy[4] := 0;  ox[4] := -1;
  oy[5] := 0;  ox[5] := 1;
  oy[6] := 1;  ox[6] := -1;
  oy[7] := 1;  ox[7] := 0;
  oy[8] := 1;  ox[8] := 1;
  px := 40;
  score := 0;
  lives := 3;
  cool := 0;
  state := 0;
  j := 1;
  while j <= 8 do begin
    ex[j] := rnd * 77 + 2;
    ey[j] := rnd * 12;
    ea[j] := 1;
    j := j + 1
  end;
  while lives > 0 do begin
    clr;
    k := inkey;
    fired := 0;
    if k = 65 then k := 97;
    if k = 68 then k := 100;
    if k = 122 then k := 32;
    if k = 97 then begin
      if px > 2 then px := px - 1
    end;
    if k = 100 then begin
      if px < 78 then px := px + 1
    end;
    if k = 27 then begin
      k2 := inkey;
      k3 := inkey;
      if k3 = 68 then begin
        if px > 2 then px := px - 1
      end;
      if k3 = 67 then begin
        if px < 78 then px := px + 1
      end
    end;
    if cool > 0 then cool := cool - 1;
    if k = 32 then begin
      if cool = 0 then begin
        b := 1;
        while b <= 6 do begin
          if ba[b] = 0 then begin
            if fired = 0 then begin
              bx[b] := px;
              by[b] := 19;
              ba[b] := 1;
              fired := 1;
              cool := 6
            end
          end;
          b := b + 1
        end
      end
    end;
    j := 1;
    while j <= 8 do begin
      if ea[j] = 1 then begin
        ey[j] := ey[j] + 1;
        if ey[j] > 21 then begin
          ex[j] := rnd * 77 + 2;
          ey[j] := 0
        end
      end;
      j := j + 1
    end;
    hit := 0;
    j := 1;
    while j <= 8 do begin
      if ea[j] = 1 then begin
        if hit = 0 then begin
          if ey[j] = 20 then begin
            dx := ex[j] - px;
            if dx > -2 then begin
              if dx < 2 then begin
                lives := lives - 1;
                hit := 1;
                state := 1;
                boomx := px;
                ex[j] := rnd * 77 + 2;
                ey[j] := 0
              end
            end
          end
        end
      end;
      j := j + 1
    end;
    if lives < 0 then lives := 0;
    b := 1;
    while b <= 6 do begin
      if ba[b] = 1 then begin
        by[b] := by[b] - 1;
        if by[b] < 1 then ba[b] := 0
      end;
      b := b + 1
    end;
    b := 1;
    while b <= 6 do begin
      if ba[b] = 1 then begin
        j := 1;
        while j <= 8 do begin
          if ea[j] = 1 then begin
            if bx[b] = ex[j] then begin
              dy := by[b] - ey[j];
              if dy > -2 then begin
                if dy < 2 then begin
                  ea[j] := 0;
                  ba[b] := 0;
                  score := score + 10;
                  ex[j] := rnd * 77 + 2;
                  ey[j] := 0;
                  ea[j] := 1
                end
              end
            end
          end;
          j := j + 1
        end
      end;
      b := b + 1
    end;
    write('\e[1;1H\e[97mSCORE='); write(score); write('  LIVES='); write(lives); writeln('');
    j := 1;
    while j <= 8 do begin
      if ea[j] = 1 then begin
        row := ey[j];
        if row > 0 then begin
          if row < 22 then begin
            write('\e['); write(row); write(';'); write(ex[j]); write('H\e[91mV')
          end
        end
      end;
      j := j + 1
    end;
    b := 1;
    while b <= 6 do begin
      if ba[b] = 1 then begin
        write('\e['); write(by[b]); write(';'); write(bx[b]); write('H\e[93m|')
      end;
      b := b + 1
    end;
    write('\e[20;'); write(px); write('H\e[96mA');
    flush;
    sleep 0.06;
    if state = 1 then begin
      f := 1;
      while f <= 24 do begin
        clr;
        write('\e[1;1H\e[97mSCORE='); write(score); write('  LIVES='); write(lives); writeln('');
        j := 1;
        while j <= 8 do begin
          if ea[j] = 1 then begin
            row := ey[j];
            if row > 0 then begin
              if row < 22 then begin
                write('\e['); write(row); write(';'); write(ex[j]); write('H\e[91mV')
              end
            end
          end;
          j := j + 1
        end;
        b := 1;
        while b <= 6 do begin
          if ba[b] = 1 then begin
            write('\e['); write(by[b]); write(';'); write(bx[b]); write('H\e[93m|')
          end;
          b := b + 1
        end;
        r := f div 4;
        if r > 3 then r := 3;
        i := 1;
        while i <= 8 do begin
          row := 20 + oy[i] * r;
          col := boomx + ox[i] * r;
          if row > 0 then begin
            if row < 23 then begin
              if col > 0 then begin
                if col < 81 then begin
                  write('\e['); write(row); write(';'); write(col);
                  if r < 2 then write('H\e[93m') else write('H\e[91m');
                  if r = 0 then write('*') else if r = 1 then write('+') else write('x')
                end
              end
            end
          end;
          i := i + 1
        end;
        flush;
        sleep 0.125;
        f := f + 1
      end;
      px := 40;
      cool := 0;
      state := 0
    end
  end;
  write('\e[22;1H\e[97mGAME OVER  SCORE='); write(score); writeln('')
end.
