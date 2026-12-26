// Kernel/BlkDev/DskFile.HC tries both resident spellings before the disk.
// Deleting a file leaves its HTT_FILE entry until a subsequent FileWrite.
Bool ResidentText(U8 *name,U8 *expected,Bool compressed)
{
  I64 size,attr;
  U8 *s=FileRead(name,&size,&attr);
  Bool okay=s && size==StrLen(expected) && !StrCmp(s,expected) &&
        !(attr&RS_ATTR_RESIDENT) && ToBool(attr&RS_ATTR_COMPRESSED)==compressed;
  Free(s);
  return okay;
}

U0 ResidentFallback()
{
  I64 bits=0,letter=DrvNextFreeLet('A');
  U8 *plain=MStrPrint("%C:/Spell.TXT",letter),*zip=MStrPrint("%s.Z",plain);
  U8 *buf=CAlloc(BLK_SIZE),*disk=CAlloc(128*BLK_SIZE);
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CHash *saved;
  bd->max_blk=127;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) throw('Drive');
  MemCpy(buf,"plain",5);
  if (FileWrite(plain,buf,5) && FileWrite(zip,"four",4,0,RS_ATTR_RESIDENT))
    bits|=1;
  saved=HashFind(zip,adam_task->hash_table,HTT_FILE);
  if (saved && ResidentText(plain,"four",TRUE) &&
      ResidentText(zip,"four",TRUE)) bits|=2;
  if (FileWrite(zip,"nine",4,0,RS_ATTR_RESIDENT) &&
      saved==HashFind(zip,adam_task->hash_table,HTT_FILE) &&
      ResidentText(plain,"nine",TRUE)) bits|=4;
  if (Del(zip)==1 && !FileFind(zip) && FileFind(plain)) bits|=8;
  if (saved==HashFind(zip,adam_task->hash_table,HTT_FILE) &&
      ResidentText(zip,"nine",TRUE) && ResidentText(plain,"nine",TRUE)) bits|=16;
  if (FileWrite(zip,"five",4) && !HashFind(zip,adam_task->hash_table,HTT_FILE))
    bits|=32;
  if (ResidentText(zip,"five",TRUE) && ResidentText(plain,"plain",FALSE))
    bits|=64;
  if (Del(zip)==1 && ResidentText(zip,"plain",FALSE) && Del(plain)==1)
    bits|=128;
  BlkDevDel(bd);
  Free(disk);
  Free(buf);
  Free(plain);
  Free(zip);
  "Resident spellings %X DONE\n",bits;
}
ResidentFallback;
