// ACInit.HC skips an embedded cursor only when the bitmap excludes it.
I64 ACBitmapProbe()
{
  Bool on=AutoComplete(OFF),bit;
  CAutoCompleteGlbls saved;
  U8 buf[48];
  CHashAC *word;
  I64 bits=0,i;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  ac.hash_table=HashTableNew(16,adam_task);
  ac.num_words=0;
  StrCpy(buf,"!A!B!!C! !ABC !!AB");
  for (i=0;buf[i];i++) if (buf[i]=='!') buf[i]=CH_CURSOR;
  ACSingleFileAdd(buf);
  word=HashFind("ABC",ac.hash_table,HTT_WORD);
  if (word && word->hits==2 && ac.num_words==2) bits|=1;
  if (!StrCmp(buf+1,"ABC") && !StrCmp(buf+10,"ABC") && !StrCmp(buf+16,"AB"))
    bits|=2;
  StrCpy(buf,"!A!B! !A!B!");
  for (i=0;buf[i];i++) if (buf[i]=='!') buf[i]=CH_CURSOR;
  bit=LBts(char_bmp_alpha_numeric,CH_CURSOR);
  ACSingleFileAdd(buf);
  LBEqu(char_bmp_alpha_numeric,CH_CURSOR,bit);
  if (*buf==CH_CURSOR && buf[2]==CH_CURSOR && buf[4]==CH_CURSOR &&
      !buf[5] && !StrCmp(buf,buf+6)) bits|=4;
  word=HashFind(buf,ac.hash_table,HTT_WORD);
  if (word && word->hits==2 && word->use_cnt==3 && ac.num_words==3) bits|=8;
  HashTableDel(ac.hash_table);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  AutoComplete(on);
  return bits;
}

// ACInit.HC catches failed source reads. A failed dictionary load escapes.
U0 ACScanErrors()
{
  CAutoCompleteGlbls saved;
  CAutoCompleteDictGlbls dict;
  CHashTable *table;
  CHashAC *word;
  U8 *dir=DirCur,*disk=CAlloc(256*BLK_SIZE),storage[BLK_SIZE];
  I64 letter=DrvNextFreeLet('A'),bits=0,error=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  CArcCompress *arc=storage;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  Bool on=AutoComplete(OFF),enabled=Bt(&sys_run_level,RLf_AUTO_COMPLETE);
  write=&RedSeaFileWrite;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  MemCpy(&dict,&acd,sizeof(CAutoCompleteDictGlbls));
  ac.hash_table=HashTableNew(16,adam_task);
  ac.num_words=0;
  ac.cur_word=AStrNew("old");
  ac.partial_len=23;
  ac.num_fillins=5;
  acd.word_lst=AStrNew("old");
  acd.word_lst_size=4;
  acd.num_words=12;
  bd->max_blk=255;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    dv=Fs->cur_dv;
    MemSet(storage,0,sizeof(storage));
    arc->compressed_size=sizeof(CArcCompress);
    arc->compression_type=255;
    FileWrite("AA.HC","Alpha Alpha Alpha",17);
    FileWrite("AB.BIN","Binary",6);
    (*write)(dv,Fs->cur_dir,"BB.HC.Z",storage,sizeof(CArcCompress),Now,
          RS_ATTR_COMPRESSED);
    FileWrite("CC.HC","Gamma",5);
    try {
      ACMainFileLstTraverse("/*");
      bits|=1;
      if (Fs->except_ch=='Compress' && Fs->catch_except) bits|=2;
    } catch
      Fs->catch_except=TRUE;
    word=HashFind("Alpha",ac.hash_table,HTT_WORD);
    if (word && word->hits==3 && word->use_cnt==4) bits|=4;
    if (ac.num_words==1 && !HashFind("Gamma",ac.hash_table,HTT_WORD) &&
        !HashFind("Binary",ac.hash_table,HTT_WORD)) bits|=8;
    if (Fs->cur_dv==dv && !dv->owning_task && !bd->owning_task) bits|=16;
    ACMainFileLstTraverse("/CC.HC");
    if (ac.num_words==2 && HashFind("Gamma",ac.hash_table,HTT_WORD)) bits|=32;
    DirMk("Adam");
    DirMk("Adam/AutoComplete");
    Cd("Adam/AutoComplete");
    (*write)(dv,Fs->cur_dir,"ACWords.DATA.Z",storage,sizeof(CArcCompress),Now,
          RS_ATTR_COMPRESSED);
    Cd("/");
    LBts(&sys_run_level,RLf_AUTO_COMPLETE);
    try ACInit("/AA.HC");
    catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error=='Compress') bits|=64;
    if (LBtr(&ac.flags,ACf_INIT_IN_PROGRESS)) bits|=128;
    if (!Bt(&sys_run_level,RLf_AUTO_COMPLETE) && !ac.task) bits|=256;
    if (!ac.cur_word && ac.partial_len==23 && ac.num_fillins==5) bits|=512;
    word=HashFind("Alpha",ac.hash_table,HTT_WORD);
    if (word && word->hits==3 && ac.num_words==1 && ac.hash_table->mask==2047)
      bits|=1024;
    if (!acd.num_words && acd.word_lst_size==4 && !StrCmp(acd.word_lst,"old"))
      bits|=2048;

    // An error in Move comes before ACInit replaces the old hash table.
    Cd("/Adam/AutoComplete");
    (*write)(dv,Fs->cur_dir,"ACDefs.DATA.Z",storage,sizeof(CArcCompress),Now,
          RS_ATTR_COMPRESSED);
    Cd("/");
    table=ac.hash_table;
    ac.cur_word=AStrNew("prior");
    error=0;
    acd.num_words=765;
    LBts(&sys_run_level,RLf_AUTO_COMPLETE);
    try ACInit("/CC.HC");
    catch {
      error=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    if (error=='Compress' && !Bt(&sys_run_level,RLf_AUTO_COMPLETE)) bits|=4096;
    if (LBtr(&ac.flags,ACf_INIT_IN_PROGRESS)) bits|=8192;
    if (ac.hash_table==table && ac.cur_word && !StrCmp(ac.cur_word,"prior") &&
        acd.num_words==765) bits|=16384;
    if (FileFind(ACD_DEF_FILENAME_Z) && !FileFind(ACD_DEF_FILENAME) &&
        !dv->owning_task && !bd->owning_task) bits|=32768;
    Cd(dir);
    BlkDevDel(bd);
  }
  Free(disk);
  Free(dir);
  HashTableDel(ac.hash_table);
  Free(ac.cur_word);
  Free(acd.word_lst);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  MemCpy(&acd,&dict,sizeof(CAutoCompleteDictGlbls));
  LBEqu(&sys_run_level,RLf_AUTO_COMPLETE,enabled);
  AutoComplete(on);
  "AC scan errors %X %X DONE\n",bits,ACBitmapProbe;
}

ACScanErrors;
