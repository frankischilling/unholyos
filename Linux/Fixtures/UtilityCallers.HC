// Exercise file utilities on an empty private RAM disk. Keep the callers
// named below because the messages include their HolyC names.
CTask *fu_owner;
I64 fu_num;
U64 fu_hash,fu_pass,fu_results[2][3];

Bool FUText(U8 *s)
{
  if (Fs!=fu_owner) return FALSE;
  if (StrMatch("ERROR:",s) || StrMatch("WARNING:",s)) {
    fu_num++;
    while (*s) fu_hash=fu_hash*131^*s++;
  }
  return TRUE;
}

U0 FUCall(CDrv *dv,U8 *mask,I64 i,Bool bad)
{
  I64 old=dv->fs_type,exc=0,res=-1,expected=-1,code=0;
  U8 *saved_mask,**words,abs[STR_LEN];
  CFile *f=NULL;
  Bool (*copy)(U8 *,U8 *);
  I64 flags,n;
  if (dv!=Fs->cur_dv || dv->bd->type!=BDT_RAM) return;
  if (i==23) {
    saved_mask=god.word_file_mask;
    words=god.words;
    n=god.num_words;
    flags=god.word_fuf_flags;
    god.word_file_mask=NULL;
    god.words=NULL;
    god.num_words=0;
  }
  copy=&CopySingleZ;
  StrPrint(abs,"%C:/NoFile",Drv2Let(dv));
  if (bad) dv->fs_type=0;
  try {
    switch (i) {
      case 0: Touch(mask); break;
      case 1: res=Size(mask); break;
      case 2: res=FF(mask); break;
      case 3: res=Zip(mask); break;
      case 4: res=Unzip(mask); break;
      case 5: ZipRep(mask); break;
      case 6: CursorRem(mask); break;
      case 7: Collapse(mask); break;
      case 8: res=DocOpt(mask); break;
      case 9: res=Find("FU",mask); break;
      case 10: res=LineRep(mask); break;
      case 11: res=SizeRep(mask); break;
      case 12: res=LinkChk(mask); break;
      case 13: Merge(mask,mask); break;
      case 14: NewFiles(mask); break;
      case 15: res=Words(mask); break;
      case 16: res=LongLines(mask); break;
      case 17: SU(mask,0); break;
      case 18: S2T(mask); break;
      case 19: ToDolDoc(mask); break;
      case 20: res=GR2MV(,mask); break;
      case 21: res=FileOcc("FU",mask); break;
      case 22: ACMainFileLstTraverse(mask); break;
      case 23: res=GodInit(mask); break;
      case 24: TouchFile(abs,"+?"); break;
      case 25: res=Copy(mask,"Out"); break;
      case 26: res=Move(mask,"Out"); break;
      case 27: res=DelTree(mask); break;
      case 28: res=CopyTree(mask,"Out"); break;
      case 29: res=CopySingle(abs,"Out"); break;
      case 30: res=CopySingle(abs,"Out.BIN.Z"); break;
      case 31: res=(*copy)(abs,"Out.BIN.Z"); break;
      case 32: case 33: case 34: case 35: case 36: case 37:
        if (!bad) StrPrint(abs,"%C:/Missing/NoFile",Drv2Let(dv));
        switch (i) {
          case 32: f=FOpen(abs,"r"); break;
          case 33: f=FOpen(abs,"rc"); break;
          case 34: f=FOpen(abs,"w"); break;
          case 35: f=FOpen(abs,"w+"); break;
          case 36: f=FOpen(abs,"w",1); break;
          case 37: f=FOpen(abs,"w+",1); break;
        }
        res=0;
        if (f) res=f->flags;
        FClose(f);
        break;
      case 38: res=CopyTree(mask,"Out",FALSE); break;
    }
  } catch {
    exc=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->fs_type=old;
  if (i==23) {
    Free(god.word_file_mask);
    Free(god.words);
    god.word_file_mask=saved_mask;
    god.words=words;
    god.num_words=n;
    god.word_fuf_flags=flags;
  }
  if (bad && i==33)
    code='File';
  else if (bad && i==38)
    expected=1;
  else if (bad && i>=36)
    code='Drv';
  else if (bad && (i==34 || i==35))
    expected=FF_WRITE|FF_NEW_FILE|FF_NEEDS_WRITE;
  else if (i && (i<5 || i>=8 && i<=12 || i>=15 && i<=16 ||
                 i>=20 && i<=21 || i==23 || i>=25))
    expected=0;
  if (exc==code && dv==Fs->cur_dv && res==expected)
    fu_pass|=1<<i;
}

U0 FUSub(CDrv *dv,U8 *mask,Bool bad)
{
  I64 i;
  fu_pass=fu_num=0;
  fu_hash=1;
  for (i=0;i<39;i++)
    FUCall(dv,mask,i,bad);
  fu_results[bad][0]=fu_pass;
  fu_results[bad][1]=fu_num;
  fu_results[bad][2]=fu_hash;
}

U0 FURun()
{
  I64 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CKeyDevEntry *hook;
  U8 *saved=DirCur,*ram;
  Bool raw;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) &&
      Fs->cur_dv->bd==bd && bd->type==BDT_RAM) {
    raw=Raw(ON);
    fu_owner=Fs;
    hook=KeyDevAdd(NULL,&FUText,0x20000000);
    FUSub(Fs->cur_dv,"NoFile*",TRUE);
    FUSub(Fs->cur_dv,"Missing/NoFile*",FALSE);
    KeyDevRem(hook);
    fu_owner=NULL;
    Raw(raw);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  "Utility callers %X %d %X DONE\n",
    fu_results[1][0],fu_results[1][1],fu_results[1][2];
  "Missing callers %X %d %X DONE\n",
    fu_results[0][0],fu_results[0][1],fu_results[0][2];
}
FURun;

Bool FUDriveColors(CHashTable *h)
{
  CHashExport *bg=HashSingleTableFind("blkdev_text_attr",h,HTT_EXPORT_SYS_SYM);
  CHashExport *fg=HashSingleTableFind("drv_text_attr",h,HTT_EXPORT_SYS_SYM);
  static U8 backgrounds[6]={BLACK,LTCYAN,WHITE,LTGREEN,LTRED,LTBLUE};
  static U8 foregrounds[3]={BLACK,BLUE,RED};
  U8 letter=Let2Let;
  if (!bg || !fg || bg->type!=(HTT_EXPORT_SYS_SYM|HTF_IMM) || fg->type!=bg->type ||
      MemCmp(bg->val,backgrounds,sizeof(backgrounds)) ||
      MemCmp(fg->val,foregrounds,sizeof(foregrounds)))
    return FALSE;
  return DrvTextAttrGet==(backgrounds[Let2BlkDevType(letter)]<<4|foregrounds[letter%3]);
}

Bool FUAdam()
{
  CHashTable *h=adam_task->hash_table;
  CHash *e;
  I64 i,t,repeated=0;
  if (!h || h->next!=cmp.asm_hash || h->mask!=1023 ||
      !HashSingleTableFind("FF",h,HTT_FUN) ||
      !HashSingleTableFind("CTask",h,HTT_CLASS) ||
      !HashSingleTableFind("blkdev",h,HTT_GLBL_VAR) ||
      !HashSingleTableFind("SYS_KERNEL",h,HTT_EXPORT_SYS_SYM) ||
      !HashSingleTableFind("CFileNameTo",h,HTT_EXPORT_SYS_SYM) || !FUDriveColors(h))
    return FALSE;
  for (i=0;i<=h->mask;i++)
    for (e=h->body[i];e;e=e->next) {
      t=e->type&HTG_TYPE_MASK;
      if (t==HTT_EXPORT_SYS_SYM && HashSingleTableFind(e->str,h,HTT_FUN|HTT_GLBL_VAR))
        return FALSE;
      if (t&(HTT_FUN|HTT_GLBL_VAR|HTT_CLASS|HTT_DEFINE_STR) &&
          HashSingleTableFind(e->str,h,t)!=e) {
        if (t==HTT_FUN && !StrCmp(e->str,"DrawIt")) repeated|=1;
        else if (t==HTT_FUN && !StrCmp(e->str,"MakeAll")) repeated|=2;
        else if (t==HTT_GLBL_VAR && !StrCmp(e->str,"winmgr")) repeated|=4;
        else if (t==HTT_DEFINE_STR && !StrCmp(e->str,"KERNEL_BIN_C")) repeated|=8;
        else if (t==HTT_DEFINE_STR && !StrCmp(e->str,"BOOT_DIR")) repeated|=16;
        else if (t==HTT_DEFINE_STR && !StrCmp(e->str,"MODULE_SIZE")) repeated|=32;
        else return FALSE;
      }
    }
  return repeated==63;
}

// Check the address and one byte inside each entry.
Bool FUSymbol(U8 *name)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *s,*want;
  I64 i,off,count=0;
  if (!f || !f->exe_addr) return FALSE;
  want=MStrPrint("&%s",name);
  for (i=0;i<2;i++)
    if (FunSegFind(f->exe_addr+i,&off)==f && off==i) {
      s=MStrPrint("%,p",f->exe_addr+i);
      if (!StrCmp(s,want)) count++;
      Free(s);
    }
  Free(want);
  return count==2;
}

I64 FUTies()
{
  CHashTable table,*old=Fs->hash_table;
  CHashFun fun;
  CHashExport ex;
  CHash *head=&fun;
  I64 off,bits=0;
  U8 *pc=CAlloc(64,Fs->code_heap);
  Bool single=SingleUser(TRUE);
  MemSet(&table,0,sizeof(CHashTable));
  MemSet(&fun,0,sizeof(CHashFun));
  MemSet(&ex,0,sizeof(CHashExport));
  table.body=&head;
  table.next=old;
  fun.type=HTT_FUN;
  ex.type=HTT_EXPORT_SYS_SYM;
  ex.val=fun.exe_addr=pc;
  Fs->hash_table=&table;
  try {
    fun.str=ex.str="FU_TEST";
    fun.next=&ex;
    if (FunSegFind(pc+1,&off)==&ex && off==1) bits|=1;
    fun.str=ex.str="FuTest";
    if (FunSegFind(pc+1,&off)==&fun && off==1) bits|=2;
    fun.str=ex.str="FU_TEST";
    head=&ex;
    fun.next=NULL;
    ex.next=&fun;
    if (FunSegFind(pc+1,&off)==&fun && off==1) bits|=4;
    table.next=NULL;
    head=&fun;
    fun.next=&ex;
    ex.next=NULL;
    fun.str=ex.str="FF";
    ex.val=fun.exe_addr=&FF;
    if (FunSegFind(fun.exe_addr+1,&off)==&ex && off==1) bits|=8;
  } catch {
    Fs->catch_except=TRUE;
  }
  Fs->hash_table=old;
  SingleUser(single);
  Free(pc);
  return bits;
}
"Utility symbols %d%d%d%d%d%d %X DONE\n",FUAdam,FUSymbol("FF"),FUSymbol("SU"),
  FUSymbol("S2T"),FUSymbol("GR2MV"),FUSymbol("U"),FUTies;
