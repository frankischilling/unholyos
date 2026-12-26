// Repeated words, several index resizes and a second scan over the
// same 2,048 buckets. Include the link order and both counters.
U0 ACLargeScan()
{
  CAutoCompleteGlbls saved;
  Bool on=AutoComplete(OFF);
  CHashAC *word;
  I64 i,j,t,rep,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *dir=DirCur,*disk=CAlloc(8192*BLK_SIZE);
  U8 *buf=CAlloc(3*1024*1024),*out=buf,*p;
  U64 digest;
  MemCpy(&saved,&ac,sizeof(CAutoCompleteGlbls));
  bd->max_blk=8191;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter) ||
      Fs->cur_dv->bd!=bd || bd->type!=BDT_RAM)
    throw('Drv');
  for (rep=0;rep<3;rep++)
    for (i=0;i<65536;i++) {
      StrPrint(out,"%C%05X Case ",'A'+i%25,i);
      out+=StrLen(out);
    }
  if (!FileWrite("Scan.TXT",buf,out-buf))
    throw('File');
  Free(buf);
  ac.num_words=0;
  ac.hash_table=HashTableNew(2048,adam_task);
  for (j=0;j<2;j++) {
    t=GetTSC;
    ACMainFileLstTraverse("/Scan.TXT");
    t=GetTSC-t;
    digest=0;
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
    "AC large %d %d %016X DONE\n",j,ac.num_words,digest;
    "AC large ticks %d %d\n",j,t;
  }
  HashTableDel(ac.hash_table);
  Cd(dir);
  BlkDevDel(bd);
  Free(disk);
  Free(dir);
  MemCpy(&ac,&saved,sizeof(CAutoCompleteGlbls));
  AutoComplete(on);
}

ACLargeScan;
