I64i ts_sel=3,ts_total=0;

switch (ts_sel) {
  case 2...4: ts_total+=5;
  case: ts_total+=3; break;
  default: ts_total=-1;
}
switch [ts_sel-2] {
  case 0: ts_total=-2; break;
  case 1: ts_total*=5; break;
}
switch (ts_sel) {
  case -1: ts_total=-3; break;
  default: ts_total++;
}
lock ts_total++;

I64i TopBreakValid()
{
  I64i i,j,continue=0,checks=0;
  for (i=0;i<5;i++) {
    if (i==2) break;
    continue++;
  }
  if (i==2 && continue==2) checks|=1;
  i=0;
  while (i<5) {
    i++;
    if (i==3) break;
  }
  if (i==3) checks|=2;
  i=0;
  do {
    i++;
    if (i==3) break;
  } while (i<5);
  if (i==3) checks|=4;
  for (i=0;i<3;i++) {
    switch (i) {
      case 0: break;
      case 1: for (j=0;j<3;j++) if (j==1) break;
              if (j==1) checks|=8;
              break;
      default: checks|=16;
    }
  }
  if (i==3) checks|=32;
  lock {while (i<5) break;}
  for (i=0;i<3;i++) {
    if (i==1) goto top_next;
    continue++;
top_next:
  }
  if (continue==4) checks|=64;
  return checks;
}

#ifjit
I64i TopBreakReject(U8 *source)
{
  I64i result=0;
  try {
    ExePutS2(source);
  } catch {
    if (Fs->except_ch=='Compiler') result|=1;
    Fs->catch_except=TRUE;
  }
  if (FileWrite("TopReject.HC",source,StrLen(source)) &&
        Cmp("TopReject.HC",,"TopReject.BIN")>0)
    result|=2;
  return result;
}

U0 TopBreakRejects()
{
  U8 *sources[6];
  I64i i,r,jit=0,aot=0;
  Bool old_silent=Silent(TRUE);
  sources[0]="U0 TBNoContinue(){while(1) continue;}";
  sources[1]="I64 TBNoTernary(){return 1?1:2;}";
  sources[2]="U0 TBBareBreak(){break;}";
  sources[3]="U0 TBLockBreak(){while(1) lock {break;}}";
  sources[4]="#ifaot\nimport U0 SysTry(U8 *,U8 *);import U0 SysUntry();\n#endif\n"
             "U0 TBTryBreak(){while(1) try {break;} catch {}}";
  sources[5]="#ifaot\nimport U0 SysTry(U8 *,U8 *);import U0 SysUntry();\n#endif\n"
             "U0 TBCatchBreak(){while(1) try {} catch {break;}}";
  for (i=0;i<6;i++) {
    r=TopBreakReject(sources[i]);
    if (r&1) jit|=1<<i;
    if (r&2) aot|=1<<i;
  }
  Silent(old_silent);
  "Top rejects %X %X\n",jit,aot;
}
TopBreakRejects;
#endif

public I64i _TopStmtResult()
{
  if (TopBreakValid==127) return ts_total;
  return -TopBreakValid;
}
