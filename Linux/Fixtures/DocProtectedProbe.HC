U0 DocProtectedProbe()
{
  U8 *name="T:/Misc/Tour/Tour3.IN",*before,*after;
  CDoc *doc;
  I64 i,n,m,res=0;

  if (!FileFind(name))
    name="T:/Misc/Tour/Tour3.IN.Z";
  before=FileRead(name,&n);
  if (before && n>0 && Let2BlkDev('T')->flags&BDF_READ_ONLY) {
    for (i=0;i<4;i++) {
      doc=DocNew(name);
      DocPrint(doc,"replacement\n");
      try {
        switch (i) {
          case 0: FileWrite(name,"new",3); break;
          case 1: DocWrite(doc); break;
          case 2: DocPutKey(doc,CH_CTRLS,SCF_CTRL|0x1F); break;
          case 3: DocPutKey(doc,0,SC_F5); break;
        }
      } catch {
        if (Fs->except_ch=='BlkDev')
          res|=1<<i;
        Fs->catch_except=TRUE;
      }
      DocDel(doc);
    }
    after=FileRead(name,&m);
    if (after && n==m && !MemCmp(before,after,n))
      res|=16;
    Free(after);
  }
  Free(before);
  Cd("T:/Home");
  "Protected saves %X DONE\n",res;
}

DocProtectedProbe;
