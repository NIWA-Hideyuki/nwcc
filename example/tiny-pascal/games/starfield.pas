/* starfield.pas - parallax starfield (Tiny Pascal port, array version)
 * The BASIC original keeps 120 stars in sy()/sx()/sp() arrays.  This port uses
 * the same structure with 8 stars: sy[1..8], sx[1..8], sp[1..8] replace the old
 * named scalars sy0..sy7 / sx0..sx7 / sp0..sp7, and one loop drives all stars.
 * Fast stars are white (\e[97m), medium cyan (\e[96m), slow gray (\e[90m).
 * ANSI coordinates use one-argument write() calls:
 * write('\e['); write(row); write(';'); write(col); write('H..').
 * 120 frames x 0.05s sleep preserves the original speed. */
program starfield;
var sy: array[1..8] of integer;
    sx: array[1..8] of integer;
    sp: array[1..8] of integer;
    frame, i, row, col, ci: integer;
begin
  i := 1;
  while i <= 8 do begin
    sy[i] := rnd * 21;
    sx[i] := rnd * 79;
    sp[i] := rnd * 3 + 1;
    i := i + 1
  end;
  frame := 1;
  while frame <= 120 do begin
    clr;
    i := 1;
    while i <= 8 do begin
      row := sy[i]; col := sx[i] + 2; ci := rnd * 3;
      if row > 0 then begin
        write('\e['); write(row); write(';'); write(col);
        if sp[i] = 3 then write('H\e[97m') else if sp[i] = 2 then write('H\e[96m') else write('H\e[90m');
        if ci = 0 then write('.') else if ci = 1 then write('*') else write('+')
      end;
      sy[i] := sy[i] + sp[i];
      if sy[i] > 22 then sy[i] := 0;
      i := i + 1
    end;
    flush;
    sleep 0.05;
    frame := frame + 1
  end
end.
