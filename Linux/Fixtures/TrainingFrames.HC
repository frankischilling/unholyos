// Follow the heap calls from Terry A. Davis's Training.HC,
// TaskSettings.HC and StrPrint.HC, including a growing quoted field.
CTask *trf_owner;
I64 trf_n,trf_pos,trf_len[1024],trf_pc[1024][9];

U0 TrfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==trf_owner && trf_n<1024) {
    j=trf_n++;
    bp=*bp;
    trf_len[j]=bp[2];
    trf_pc[j][0]=p;
    for (i=1;i<9;i++) trf_pc[j][i]=Caller(i);
  }
}

U0 TrfFree(U8 *p)
{
  I64 i,j;
  if (Fs==trf_owner && trf_n<1024) {
    j=trf_n++;
    trf_len[j]=-1;
    trf_pc[j][0]=p;
    for (i=1;i<9;i++) trf_pc[j][i]=Caller(i);
  }
}

U8 *TrfName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(trf_pc[j][i],&off);
  if (h && h->str && off>0 && ChkPtr(h->str)) return h->str;
  return "";
}

Bool TrfPath(U8 *path,...)
{
  I64 i,j,k,n;
  U8 *p,*name;
  for (i=0;i<argc;i++) {
    j=trf_pos++;
    if (j>=trf_n || trf_len[j]!=argv[i]) return FALSE;
    if (argv[i]<0) {
      if (StrCmp(TrfName(j,1),"Free")) return FALSE;
    } else if (StrCmp(TrfName(j,1),"MAlloc")) return FALSE;
    k=2;
    p=path;
    while (*p) {
      if (k>=8) return FALSE;
      name=TrfName(j,k++);
      n=StrLen(name);
      if (!n || StrNCmp(name,p,n)) return FALSE;
      p+=n;
      if (*p && *p++!=' ') return FALSE;
    }
    if (StrCmp(TrfName(j,k),"TrfRun")) return FALSE;
  }
  return TRUE;
}

Bool TrfKey()
{
  trf_pos=0;
  return TrfPath("StrNew Char2KeyName ScanCode2KeyName KeyMapKeyMStrPrint KeyMapKeyPrint",4) &&
         TrfPath("ScanCode2KeyName KeyMapKeyMStrPrint KeyMapKeyPrint",-1) &&
         TrfPath("StrNew ScanCode2KeyName KeyMapKeyMStrPrint KeyMapKeyPrint",13) &&
         TrfPath("StrPrintJoin MStrPrint KeyMapKeyMStrPrint KeyMapKeyPrint",144) &&
         TrfPath("MPrintQ StrPrintJoin MStrPrint KeyMapKeyMStrPrint KeyMapKeyPrint",144) &&
         TrfPath("StrPrintJoin MStrPrint KeyMapKeyMStrPrint KeyMapKeyPrint",-1) &&
         TrfPath("StrNew MStrPrint KeyMapKeyMStrPrint KeyMapKeyPrint",62) &&
         TrfPath("MStrPrint KeyMapKeyMStrPrint KeyMapKeyPrint",-1) &&
         TrfPath("KeyMapKeyMStrPrint KeyMapKeyPrint",-1,-1) &&
         TrfPath("StrPrintJoin Print KeyMapKeyPrint",144) &&
         trf_pc[0][0]==trf_pc[1][0] && trf_pc[4][0]==trf_pc[5][0] &&
         trf_pc[3][0]==trf_pc[7][0] && trf_pc[2][0]==trf_pc[8][0];
}

Bool TrfQuote(I64 start)
{
  trf_pos=start;
  return TrfPath("StrPrintJoin MStrPrint",144) &&
         TrfPath("MPrintQ StrPrintJoin MStrPrint",144) &&
         TrfPath("SPutChar MPrintQ StrPrintJoin MStrPrint",289,-1,593,-1) &&
         TrfPath("SPutChar OutStr StrPrintJoin MStrPrint",289,-1,593,-1) &&
         TrfPath("StrPrintJoin MStrPrint",-1) &&
         TrfPath("StrNew MStrPrint",511) && TrfPath("MStrPrint",-1) &&
         TrfPath("StrPrintJoin MStrPrint",144) &&
         TrfPath("MPrintq StrPrintJoin MStrPrint",144) &&
         TrfPath("SPutChar MPrintq StrPrintJoin MStrPrint",289,-1) &&
         TrfPath("SPutChar OutStr StrPrintJoin MStrPrint",289,-1) &&
         TrfPath("StrPrintJoin MStrPrint",-1) &&
         TrfPath("StrNew MStrPrint",256) && TrfPath("MStrPrint",-1) &&
         TrfPath("",-1,-1);
}

Bool TrfBoundary(I64 first)
{
  trf_pos=first;
  return TrfPath("StrPrintJoin MStrPrint",144) &&
         TrfPath("SPutChar OutStr StrPrintJoin MStrPrint",289,-1) &&
         TrfPath("StrNew MStrPrint",146) && TrfPath("MStrPrint",-1) && TrfPath("",-1) &&
         TrfPath("StrPrintJoin MStrPrint",144) &&
         TrfPath("SPutChar StrPrintJoin MStrPrint",289,-1) &&
         TrfPath("StrNew MStrPrint",145) && TrfPath("MStrPrint",-1) && TrfPath("",-1) &&
         TrfPath("StrPrintJoin MStrPrint",144) &&
         TrfPath("StrNew MStrPrint",144) && TrfPath("MStrPrint",-1) && TrfPath("",-1) &&
         trf_pos==trf_n;
}

Bool TrfSettings(I64 start,I64 end)
{
  trf_pos=start;
  return TrfPath("CAlloc SettingsPush",sizeof(CTaskSettings)) &&
         TrfPath("DirCur SettingsPush",4) && TrfPath("Cd SettingsPop",-1) &&
         TrfPath("StrNew Cd SettingsPop",2) &&
         TrfPath("StrNew MStrUtil Cd SettingsPop",1,1) &&
         TrfPath("MStrUtil Cd SettingsPop",-1) &&
         TrfPath("Cd SettingsPop",3,3,-1) &&
         TrfPath("StrNew Cd SettingsPop",2) && TrfPath("Cd SettingsPop",-1,-1,-1) &&
         TrfPath("SettingsPop",-1,-1) && trf_pos==end &&
         trf_pc[start][0]==trf_pc[end-1][0] && trf_pc[start+1][0]==trf_pc[end-2][0];
}

U0 TrfRun()
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*stk=GetRSP,*dir=DirCur;
  I64 i,bits=0,tag=0,tip=0,settings=0,quote=0,bare=0,seed=Fs->rand_seed;
  CDoc *doc=DocNew,*saved=Fs->put_doc;
  CHashFun *h=HashFind("KeyMapKeyPrint",Fs->hash_table,HTT_FUN);
  U0 (*pr)(I64 sc,U8 *callback,U8 *desc,CTask *task);
  U8 text[256],*quoted,*plain,*file="B:/Trf.DD",*s="*ONE\nDetail\n*TWO\nOther\n";
  MemSet(text,34,255);
  text[255]=0;
  if (h && !Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) &&
      !FileFind(file) && FileWrite(file,s,StrLen(s))) {
    pr=h->exe_addr;
    Cd("B:/");
    Fs->put_doc=doc;
    Seed(12345);
    trf_n=0;
    trf_owner=Fs;
    try {
      ext[EXT_HEAPLOG_MALLOC]=&TrfAlloc;
      ext[EXT_HEAPLOG_FREE]=&TrfFree;
      LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      (*pr)(SC_TAB+SCF_CTRL+SCF_ALT,NULL,"Cmd /Window",NULL);
      tip=trf_n;
      TipOfDay(file);
      settings=trf_n;
      SettingsPush(,TSF_SAME_SONG);
      SettingsPop(,TSF_SAME_SONG);
      quote=trf_n;
      quoted=MStrPrint("%Q",text);
      plain=MStrPrint("%q",quoted);
      if (StrLen(quoted)==510 && !StrCmp(text,plain)) bits|=1;
      Free(plain);
      Free(quoted);
      bare=trf_n;
      for (i=STR_LEN+1;i>=STR_LEN-1;i--) {
        text[i]=0;
        plain=MStrPrint("%s",text);
        if (StrCmp(plain,text)) bits&=~1;
        Free(plain);
      }
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    } catch {
      LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
      tag=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    Fs->put_doc=saved;
    Fs->rand_seed=seed;
    Cd(dir);
    Del(file,,,FALSE);
    if (TrfKey) bits|=2;
    for (i=tip;i<settings;i++)
      if (trf_len[i]==144) {
        trf_pos=i;
        if (TrfPath("StrPrintJoin Print TipOfDay",144)) bits|=4;
      }
    if (TrfSettings(settings,quote)) bits|=8;
    if (TrfQuote(quote) && trf_pos==bare) bits|=16;
    if (TrfBoundary(bare)) bits|=64;
    if (GetRSP==stk && trf_n<1024) bits|=32;
  }
  Free(dir);
  DocDel(doc);
  "Training frames %X %X DONE\n",bits,tag;
}
TrfRun;
