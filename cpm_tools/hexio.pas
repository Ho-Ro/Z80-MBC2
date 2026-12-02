{ https://mark-ogden.uk/mirrors/www.cirsovius.de/CPM/Projekte/Artikel/TP/DirDisk/DirDisk.html }
{ INCLUDE-FILE HEXIO.PAS: }


type  string2 = string[2];


function HexVal(s: string2): integer; { ASCII-Eingabe in Byte umwandeln }
var i, j, m, n: integer;
  function NibbleVal (c: char): integer;
  begin
      c := UpCase (c);
      if not (c in ['0'..'9', 'A'..'F']) then NibbleVal := 256
         else if (c > '9') then NibbleVal := ord (c) - $37
                           else NibbleVal := ord (c) - $30
  end; { NibbleVal }
begin { HexVal }
      m := NibbleVal (s[1]);
      if (length (s) = 1) then HexVal := m
      else begin
           n := NibbleVal (s[2]);
           HexVal := 16 * m + n
      end
end; { HexVal }


procedure WriteNibble (b: byte);
begin
  b := b + $30; if (b > $39) then b := b + 7; write( chr( b ) )
end;


procedure WriteHex (b: byte); { Byte als zweistellige Hexzahl ausgeben }
var b1: byte;
begin
  b1 := b shr 4;   WriteNibble( b1 );
  b1 := b and $0F; WriteNibble( b1 )
end;


procedure WriteHex3 (w: integer); { Integer als dreistellige Hexzahl ausgeben }
begin
  WriteNibble( Hi( w ) and $0F );
  WriteHex( Lo ( w ) );
end;


procedure WriteHex4 (w: integer); { Integer als vierstellige Hexzahl ausgeben }
begin
  WriteHex( Hi( w ) );
  WriteHex( Lo ( w ) );
end;
