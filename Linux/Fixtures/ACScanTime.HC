// Use the word distribution from DictionaryMarkerProbe.HC on a RAM drive.
// Include directory traversal, FileRead and hash growth in each sample.
U0 ACScanTime()
{
  CAutoCompleteGlbls saved;
  Bool on=AutoComplete(OFF);
  CHashAC *word;
  I64 i,j,t,rep,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *dir=DirCur,*disk=CAlloc(1024*BLK_SIZE);
  U8 *buf=CAlloc(512*1024),*out=buf,*p;
  U64 digest;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  bd->max_blk=1023;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter) ||
      Fs->cur_dv->bd!=bd || bd->type!=BDT_RAM)
    throw('Drv');
  for (rep=0;rep<8;rep++)
    for (i=0;i<2048;i++) {
      StrPrint(out,"Frequent W%04X Case case ",i);
      out+=StrLen(out);
    }
  if (!FileWrite("Scan.TXT",buf,out-buf))
    throw('File');
  Free(buf);
  for (j=0;j<9;j++) {
    ac.num_words=0;
    ac.hash_table=HashTableNew(2048,adam_task);
    t=GetTSC;
    ACMainFileLstTraverse("/Scan.TXT");
    t=GetTSC-t;
    digest=14695981039346656037;
    for (i=0;i<=ac.hash_table->mask;i++) {
      word=ac.hash_table->body[i];
      while (word) {
        digest=(digest^i)*1099511628211;
        for (p=word->str;*p;p++)
          digest=(digest^*p)*1099511628211;
        digest=(digest^word->hits)*1099511628211;
        digest=(digest^word->use_cnt)*1099511628211;
        word=word->next;
      }
    }
    if (ac.num_words!=2051 || digest!=0x8D5EB8099C9CF2B3)
      throw('Scan');
    HashTableDel(ac.hash_table);
    "AC clocks %d %d\n",j,t;
  }
  Cd(dir);
  BlkDevDel(bd);
  Free(disk);
  Free(dir);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  AutoComplete(on);
  "AC timing DONE\n";
}

ACScanTime;
