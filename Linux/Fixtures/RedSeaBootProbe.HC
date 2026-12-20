// Terry A. Davis's Adam/Opt/Boot/DskISORedSea.HC, on a RAM disk.
U0 RedSeaBootProbe()
{
  CPalindromeU16 w;
  CPalindromeU32 d;
  CElTorito et;
  CDirEntry *dir=CAlloc(sizeof(CDirEntry)),*child=CAlloc(sizeof(CDirEntry)),
      *empty=CAlloc(sizeof(CDirEntry)),stage;
  CBlkDev *ram=NULL;
  CFile *f=NULL;
  U8 *buf=CAlloc(22*DVD_BLK_SIZE);
  I64 bits=0,i,c;

  FillU16Palindrome(&w,0xABCD);
  FillU32Palindrome(&d,0x12345678FEDCBA98);
  if (w.little==0xABCD && w.big==0xCDAB &&
      d.little==0xFEDCBA98 && d.big==0x98BADCFE) bits|=1;
  if (sizeof(CElTorito)==64 && sizeof(et.w)==32 && sizeof(et.zero2)==20 &&
      (&et.bootable)(I64)-(&et)(I64)==32 && (&et.load_seg)(I64)-(&et)(I64)==34 &&
      (&et.sect_cnt)(I64)-(&et)(I64)==38 && (&et.load_rba)(I64)-(&et)(I64)==40)
    bits|=2;
  dir->attr=empty->attr=RS_ATTR_DIR;
  dir->sub=child;
  dir->next=empty;
  child->size=513;
  if (RedSeaISOPass1(NULL)==512 && RedSeaISOPass1(child)==1536 &&
      RedSeaISOPass1(dir)==2560) bits|=4;
  child->size=512;
  if (RedSeaISOPass1(dir)==2048 && dir->sub==child && dir->next==empty)
    bits|=8;

  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=1023;
    if (BlkDevAdd(ram,,FALSE,TRUE)!=1) goto done;
  }
  if (!FileWrite("B:/RSStage.BIN.C",buf,777) ||
      !FileWrite("B:/RSBoot.ISO.C",buf,22*DVD_BLK_SIZE) ||
      !FileFind("B:/RSStage.BIN.C",&stage,FUF_JUST_FILES)) goto done;
  c=stage.clus;
  Free(stage.full_name);
  RedSeaISO9660Stage1("B:/RSBoot.ISO.C","B:/RSStage.BIN.C");
  f=FOpen("B:/RSBoot.ISO.C","rc");
  if (f && FBlkRead(f,buf,84,4)) {
    if (buf[0]==0xFC && buf[1]==0xB8 && buf(U16 *)[1]==0x9660) bits|=16;
    for (i=0;i<=DVD_BLK_SIZE-8;i++)
      if (*(buf+i)(U32 *)==c/4 && *(buf+i+4)(U16 *)==1+(c%4!=0) &&
          *(buf+i+6)(U16 *)==c%4) {
        bits|=32;
        break;
      }
  }
done:
  FClose(f);
  if (ram && ram->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(ram);
  Free(dir);
  Free(child);
  Free(empty);
  Free(buf);
  "RedSea boot %X DONE\n",bits;
}
RedSeaBootProbe;
