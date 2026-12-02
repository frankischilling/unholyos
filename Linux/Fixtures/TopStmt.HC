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

public I64i _TopStmtResult()
{
  return ts_total;
}
