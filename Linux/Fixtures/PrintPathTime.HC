// Compare literal and formatted paths through Terry A. Davis's
// Kernel/StrPrint.HC and Kernel/BlkDev/DskStrA.HC.
U0 PrintPathTime()
{
  I64 mode,i,j,t;
  U8 buf[STR_LEN],*s;
  for (mode=0;mode<3;mode++)
    for (i=-1;i<9;i++) {
      StrCpy(buf,"T:/Home/");
      t=GetTSC;
      switch (mode) {
        case 0:
          for (j=0;j<8192;j++) {
            buf[8]=0;
            CatPrint(buf,"Directory/STREAM.BIN");
          }
          break;
        case 1:
          for (j=0;j<8192;j++) {
            buf[8]=0;
            CatPrint(buf,"Directory/%s.BIN","STREAM");
          }
          break;
        case 2:
          for (j=0;j<256;j++) {
            s=FileNameAbs("T:/Home/Directory/STREAM.BIN");
            StrCpy(buf,s);
            Free(s);
          }
          break;
      }
      t=GetTSC-t;
      if (StrCmp(buf,"T:/Home/Directory/STREAM.BIN")) throw('File');
      if (i>=0) "Print path clocks %d %d %d\n",mode,i,t;
    }
}

PrintPathTime;
