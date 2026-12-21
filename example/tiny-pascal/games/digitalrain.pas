/* digitalrain.pas - Matrix-style digital rain (Tiny Pascal port, 80 columns)
 * Array version: the head row and speed of each of the 80 columns live in
 * head[1..80] and sp[1..80] instead of being recomputed from the column index.
 * Each column starts at a random row and falls at its own speed 1..3 rows per
 * frame, wrapping independently.  Each drop keeps a 7-char glowing tail: white
 * head (\e[97m), green tail (\e[32m).  Since write() takes ONE argument, ANSI
 * coordinates are emitted with successive calls: write('\e['); write(row);
 * write(';'); write(col); then write('H..').  120 frames x 0.1s sleep keeps a
 * ~12 second runtime; flush before sleep pushes each frame immediately. */
program digitalrain;
var head: array[1..80] of integer;
    sp: array[1..80] of integer;
    frame, col, k, rr, ci: integer;
begin
  col := 1;
  while col <= 80 do begin
    head[col] := rnd * 22 + 1;
    sp[col] := rnd * 3 + 1;
    col := col + 1
  end;
  frame := 1;
  while frame <= 120 do begin
    clr;
    col := 1;
    while col <= 80 do begin
      k := 0;
      while k < 7 do begin
        rr := head[col] - k;
        if rr > 0 then begin
          ci := (col * 13 + k * 5 + frame * 7) mod 5;
          write('\e['); write(rr); write(';'); write(col);
          if k = 0 then write('H\e[97m') else write('H\e[32m');
          if ci = 0 then write('0') else if ci = 1 then write('1') else if ci = 2 then write('A') else if ci = 3 then write('F') else write('*')
        end;
        k := k + 1
      end;
      head[col] := head[col] + sp[col];
      if head[col] > 22 then head[col] := 0;
      col := col + 1
    end;
    flush;
    sleep 0.1;
    frame := frame + 1
  end
end.
