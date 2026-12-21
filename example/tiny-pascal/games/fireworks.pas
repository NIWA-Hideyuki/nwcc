/* fireworks.pas - firework particle burst (Tiny Pascal port, array version)
 * The BASIC original simulates 3 bursts of 80 particles in px/py/vx/vy/col
 * arrays.  This port keeps that structure with ONE 8-particle burst:
 * px[1..8], py[1..8], vx[1..8], vy[1..8], col[1..8] replace the old named
 * scalars px0..px7 etc., and one loop updates/draws every particle.
 * dx[1..8]/dy[1..8] hold the 8 fixed radiation directions.  Phase machine:
 * 5 expand + 17 hold + 6 fade = 28 frames; fading particles print gray
 * (\e[90m), live ones use the bright ANSI palette.  Coordinates are emitted
 * with one-argument write() calls.  120 frames x 0.12s sleep matches timing. */
program fireworks;
var px: array[1..8] of integer;
    py: array[1..8] of integer;
    vx: array[1..8] of integer;
    vy: array[1..8] of integer;
    col: array[1..8] of integer;
    dx: array[1..8] of integer;
    dy: array[1..8] of integer;
    cx0, cy0, frame, phase, expandN, t, i, x, y: integer;
begin
  i := 1;
  while i <= 8 do begin
    col[i] := rnd * 6;
    if i = 1 then begin dx[i] := 1; dy[i] := 0 end
    else if i = 2 then begin dx[i] := -1; dy[i] := 0 end
    else if i = 3 then begin dx[i] := 0; dy[i] := 1 end
    else if i = 4 then begin dx[i] := 0; dy[i] := -1 end
    else if i = 5 then begin dx[i] := 1; dy[i] := 1 end
    else if i = 6 then begin dx[i] := -1; dy[i] := 1 end
    else if i = 7 then begin dx[i] := 1; dy[i] := -1 end
    else begin dx[i] := -1; dy[i] := -1 end;
    i := i + 1
  end;
  expandN := 5;
  phase := 0;
  frame := 1;
  while frame <= 120 do begin
    if phase = 0 then begin
      cx0 := rnd * 79 + 2;
      cy0 := rnd * 7 + 8;
      i := 1;
      while i <= 8 do begin
        px[i] := cx0; py[i] := cy0;
        t := rnd * 2 + 1;
        vx[i] := dx[i] * t;
        vy[i] := dy[i] * t;
        i := i + 1
      end
    end;
    if phase <= expandN then begin
      i := 1;
      while i <= 8 do begin
        px[i] := px[i] + vx[i];
        py[i] := py[i] + vy[i];
        i := i + 1
      end
    end;
    clr;
    i := 1;
    while i <= 8 do begin
      x := px[i]; y := py[i];
      if x > 0 then begin
        if x < 81 then begin
          if y > 0 then begin
            if y < 23 then begin
              write('\e['); write(y); write(';'); write(x);
              if phase > expandN + 17 then write('H\e[90m*')
              else begin
                write('H');
                if col[i] = 0 then write('\e[91m') else if col[i] = 1 then write('\e[93m') else if col[i] = 2 then write('\e[92m') else if col[i] = 3 then write('\e[94m') else if col[i] = 4 then write('\e[95m') else write('\e[96m');
                write('*')
              end
            end
          end
        end
      end;
      i := i + 1
    end;
    flush;
    sleep 0.12;
    phase := phase + 1;
    if phase > 28 then phase := 0;
    frame := frame + 1
  end
end.
