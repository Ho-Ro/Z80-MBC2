{ https://mark-ogden.uk/mirrors/www.cirsovius.de/CPM/Projekte/Artikel/TP/DirDisk/DirDisk.html }

function UBIOS (FN, A, BC, DE, HL: integer): integer;
{ User BIOS access with CP/M 3.0 BDOS function Nr. 50 }
{ FN = BIOS funktion number, A, BC, .. = reg values }
{ depending on Bios function returns either A, HL or 0 }

type ParameterBlock = record
                          func, Areg: byte;
                          BCreg, DEreg, HLreg: integer
                      end;

var BiosPB: ParameterBlock;
    Result: integer;

begin
    with BiosPB do begin
         func  := FN;
         Areg  := A;
         BCreg := BC;
         DEreg := DE;
         HLreg := HL;
    end;
    Result := 0;
    case FN of
         2,3,7,13,14,15,17,18,19,24:  Result := Bdos (50, Addr (BiosPB));
         9,16,20,22,25:               Result := BdosHL (50, Addr (BiosPB));
         else                         Bdos (50, Addr (BiosPB))
    end;
    UBIOS := Result
end; { UBIOS }
