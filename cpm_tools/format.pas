Program Format;  { ---- DISK FORMATTER FOR CP/M 3.0 ---- }
                 { Spin-off of DISKEDIT (c) 1984 by Gerhard Strube, Munich }

{ Usage:
    FORMAT L:                 format drive L: after confirmation
    FORMAT L: /YES            format without confirmation
    FORMAT L: /INITDIR        prepare all directory tracks for timestamps
    FORMAT L: /FULL           format complete disk, not only the directory tracks
    FORMAT L: /VERBOSE        show the disk format

  /INITDIR writes $21 into the CP/M 3 timestamp entry of every 128 byte
  record in all directory tracks; all other bytes become $E5 (erased).
  This matches the DISKEDIT (I)nitdir layout.
  /FULL formats complete disk DirTrack .. MaxTrack-1, not only up to DataTrack-1.
  The formatted drive is reset through BDOS function 37 when formatting finishes.
}

{$U+} { enable user break }

Const
  MaxSize = 1024;   { max physical sector size }
  Version = $0031;  { version number CP/M plus }

Type
  DPB_t = record             { CP/M 3.0 disk parameter block:   }
    SPT:           integer;  { number of log. Sectors Per Track }
    BSH,                     { Block SHift                      }
    BLM,                     { BLock Mask                       }
    EXM:           byte;     { block EXtent Mask                }
    DSM,                     { blocks on disk -1                }
    DRM:           integer;  { directory entries - 1            }
    AL0, AL1:      byte;     { reserved blocks for directory    }
    CKS,                     { directory checksum size          }
    OFF:           integer;  { reserv. tracks, start of dir.    }
    PSH,                     { physical record shift            }
    PSM:           byte      { physical record mask             }
  end;

Var
  Drive, DefaultDrive,
  DirTrack, DataTrack, DirNum,
  MaxSector, MaxTrack,
  Psize, LogPerPhy,
  DPB_i, i, k, ArgNum:       integer;
  Arg, Answer:               string[16];
  OptYes, OptInitDir,
  OptFull, OptVerbose:       boolean;
  ptr:                       ^DPB_t absolute DPB_i;
  PhySecBuf:                 array [1..MaxSize] of byte;


{$I UBIOS.PAS }  { external function UBIOS for BIOS calls }


Procedure Usage;
begin
  WriteLn( 'Usage: FORMAT <DRIVE>: [/YES] [/INITDIR] [/FULL] [/VERBOSE]' );
  WriteLn( '  /YES      skip the "delete all data" question' );
  WriteLn( '  /INITDIR  prepare all directory tracks for timestamps' );
  WriteLn( '  /FULL     format complete disk, not only the directory tracks' );
  WriteLn( '  /VERBOSE  show the disk format' )
end; { Usage }


Procedure Error( no: integer ); { show error message and exit program }
begin
  WriteLn;
  case no of
    0: WriteLn( 'Error: program requires CP/M 3.0 (CP/M PLUS).' );
    1: WriteLn( 'Error: invalid drive.' );
    2: WriteLn( 'Error during seek / read / write.' );
    3: WriteLn( 'Error: no drive given.' )
  end;
  Bdos( 14, DefaultDrive );  { restore status before program call }
  Halt
end; { Error }


Procedure ShowFormat;
begin
  WriteLn( 'Disk: ', k:5, ' KB, ', MaxTrack:5, ' tracks, ',
           DirNum:4, ' dir entries' );
  WriteLn( '  reserved 0..', ( DirTrack - 1 ):4, ', dir ',
           DirTrack:4, '..', ( DataTrack - 1 ):4, ', data ',
           DataTrack:4, '..', ( MaxTrack - 1 ):4 );
  WriteLn( '  ', MaxSector:4, ' logical/', ( MaxSector div LogPerPhy ):4,
           ' physical sectors of ', Psize:4, ' B' );
  if OptFull then
    WriteLn( '  format: all tracks' )
  else
    WriteLn( '  format: directory tracks only' );
  if OptInitDir then
    WriteLn( '  initdir: on' )
  else
    WriteLn( '  initdir: off' );
end; { ShowFormat }


Procedure InitBuffer( InitDir: boolean );
begin
  for i := 1 to Psize do            { fill phys. sector }
    if InitDir and (i mod $80 = $61) then  { INITDIR timestamp }
      PhySecBuf[i] := $21           { '!' for file date }
    else
      PhySecBuf[i] := $E5           { erased data }
end; { InitBuffer }


Procedure FormatDisk;
Var
  Ftrack, Psector, FirstTrack, LastTrack: integer;
begin
  if OptFull then
    begin
      FirstTrack := 0;
      LastTrack := MaxTrack - 1
    end
  else
    begin
      FirstTrack := DirTrack;
      LastTrack := DataTrack - 1
    end;

  i := UBIOS( 9, 0, Drive, 1, 0 );  { select disk }
  WriteLn( 'Formatting drive ', chr( Drive + $41 ), ':' );
  for Ftrack := FirstTrack to LastTrack do
    begin
      Write( chr( 13 ), 'Track ', Ftrack:4, ' of ', LastTrack:4 );

      if ( Ftrack >= DirTrack ) and ( Ftrack < DataTrack ) then
        InitBuffer( OptInitDir )    { all directory tracks }
      else
        InitBuffer( False );        { data / reserved track }

      for Psector := 0 to ( MaxSector div LogPerPhy ) - 1 do
        begin
          i := UBIOS( 23, 0, 1, 0, 0 );                { execute 1 sector }
          i := UBIOS( 10, 0, Ftrack, 0, 0 );           { select track }
          i := UBIOS( 11, 0, Psector, 0, 0 );          { select sector }
          i := UBIOS( 12, 0, Addr( PhySecBuf ), 0, 0); { select DMA address }
          i := UBIOS( 28, 1, 0, 0, 0 );                { select RAM bank }
          i := UBIOS( 14, 0, 0, 0, 0 );                { write phys. sector }
          if i <> 0 then Error( 2 )
        end
    end;
  Write( chr( 13 ) );
  ClrEol;
  WriteLn( 'Format complete.' )
end; { FormatDisk }


begin { MAIN PROGRAM }
  Writeln( 'FORMAT 1.0 - CP/M 3 disk formatter' );

  i := BdosHL( 12 );  { function 12: version number of operating system }
  if i <> Version then Error( 0 );

  DefaultDrive := Bdos( 25 );  { function 25: get current drive }

  { parse command line }
  Drive := -1;
  OptYes := False;
  OptInitDir := False;
  OptFull := False;
  OptVerbose := False;
  for ArgNum := 1 to ParamCount do
    begin
      Arg := ParamStr( ArgNum );
      if ( Length( Arg ) > 0 ) and ( Arg[1] = '/' ) then
        begin
          for i := 1 to Length( Arg ) do
            Arg[i] := UpCase( Arg[i] );
          if Arg = '/YES' then
            OptYes := True
          else if Arg = '/INITDIR' then
            OptInitDir := True
          else if Arg = '/FULL' then
            OptFull := True
          else if Arg = '/VERBOSE' then
            OptVerbose := True
          else
            begin
              WriteLn( 'Unknown option ', Arg );
              Usage;
              Halt
            end
        end
      else
        begin
          if ( Length( Arg ) = 2 ) and
             ( UpCase( Arg[1] ) in ['A'..'P'] ) and
             ( Arg[2] = ':' ) then
            begin
              if Drive <> -1 then
                begin
                  Usage;
                  Halt
                end;
              Drive := ord( UpCase( Arg[1] ) ) - $41
            end
          else
            begin
              WriteLn( 'Invalid drive ', Arg );
              Usage;
              Halt
            end
        end
    end;

  if Drive = -1 then
    begin
      Usage;
      Halt
    end;

  if not OptYes then
    begin
      Write( 'This will delete all data on drive ',
             chr( Drive + $41 ), ':, proceed (Y/N)? ' );
      ReadLn( Answer );
      if Length( Answer ) = 0 then
        begin
          WriteLn( 'Aborted.' );
          Halt
        end;
      if UpCase( Answer[1] ) <> 'Y' then
        begin
          WriteLn( 'Aborted.' );
          Halt
        end
    end;

  { select drive and parse its disk parameter block }
  i := UBIOS( 9, 0, Drive, 0, 0 );
  if i = 0 then Error( 1 );
  Bdos( 14, Drive );
  DPB_i := BdosHL( 31 );  { address of DPB; DPB_i and ptr share the address }

  with ptr^ do
    begin
      MaxSector := SPT;
      DirTrack := OFF;
      DirNum := DRM + 1;
      Psize := 128 shl PSH;
      LogPerPhy := 1 shl PSH;
      k := ( DSM + 1 ) * ( ( BLM + 1 ) div 8 );
      DataTrack := DirTrack + ( DRM div 4 div SPT ) + 1;
      MaxTrack := round( ( k / SPT ) * 8 + OFF )
    end;

  if OptVerbose then
    ShowFormat
  else
    WriteLn( k:5, ' KB capacity, ', MaxTrack:5, ' tracks, ',
             Psize:5, ' byte physical sector' );

  FormatDisk;

  i := Bdos( 37, 1 shl Drive );  { reset only the formatted drive }
  Bdos( 14, DefaultDrive )       { restore status before program call }
end.

