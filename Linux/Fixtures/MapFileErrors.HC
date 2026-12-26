// Compiler/CHash.HC writes a link per visible symbol and one binary
// per debug range. The probe DVD supplies B: and leaves Q: absent.
extern U0 MapFileWrite(CHashTable *table,U8 *name,U8 drive);

CHashExport *MapTestSymbol(CHashTable *table,U8 *name,I64 flags,I64 line)
{
  CHashExport *h=CAlloc(sizeof(CHashExport));
  CDbgInfo *d;
  h->type=HTT_EXPORT_SYS_SYM|flags;
  h->str=StrNew(name);
  h->src_link=MStrPrint("FL:T:/Source.HC,%d",line);
  if (line) {
    h->dbg_info=d=CAlloc(24);
    d->min_line=line;
    d->max_line=line+2;
    d->body[0]=32+line;
    d->body[1]=38+line;
    d->body[2]=41+line;
    d->body[3]=47+line;
  }
  HashAdd(h,table);
  return h;
}

U0 MapFileErrors()
{
  CHashTable *table=HashTableNew(16);
  CHashExport *a,*b;
  I64 n=0,i,x=0;
  I64 noreg err=0;
  U8 *p;
  Bool silent;
  MapTestSymbol(table,"Hidden",HTF_PRIVATE,0);
  MapTestSymbol(table,"External",HTF_IMPORT,0);
  a=MapTestSymbol(table,"Eagle",0,7);
  b=MapTestSymbol(table,"Hawk",0,12);
  MapTestSymbol(table,"Bird",0,0);
  MapFileWrite(table,"B:/Symbols.MAP.Z",'C');
  p=FileRead("B:/Symbols.MAP.Z",&n);
  if (p)
    for (i=0;i<n;i++)
      x=x*31+p[i];
  Free(p);
  silent=Silent(ON);
  if (!Let2Drv('Q',FALSE))
    try
      MapFileWrite(table,"Q:/Symbols.MAP.Z",'D');
    catch {
      err=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
  Silent(silent);
  if (StrCmp(a->src_link,"FL:T:/Source.HC,7") ||
      StrCmp(b->src_link,"FL:T:/Source.HC,12"))
    err=-1;
  HashTableDel(table);
  "Map writer %d %X %X DONE\n",n,x,err;
}
MapFileErrors;
