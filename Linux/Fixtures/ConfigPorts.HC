// Compare Mount2's generated statements with Terry A. Davis's
// Adam/ABlkDev/Mount.HC. Skip the hardware probe at both prompts.
I64 ConfigPorts()
{
  U8 *p="D3\ns0x1F7-ATAR0_CMD\n0x3F6-ATAR1_CTRL\n1Ts0x177-ATAR0_STAT\n0\n",*st;
  I64 bits=0;
  CDoc *doc=DocNew;
  while (*p)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*p++,0,0);
  if (!Mount2('T',doc,FALSE))
    bits|=1;
  st=DocSave(doc);
  if (StrMatch("bd=BlkDevNextFreeSlot('D',2);bd->unit=1;",st) &&
      StrMatch("bd->base0=0x1F7-ATAR0_CMD;bd->base1=0x3F6-ATAR1_CTRL;",st) &&
      StrMatch("BlkDevAdd(bd,3,0,0);",st))
    bits|=2;
  if (StrMatch("bd=BlkDevNextFreeSlot('T',5);bd->unit=0;",st) &&
      StrMatch("bd->base0=0x177-ATAR0_STAT;bd->base1=0;",st) &&
      StrMatch("BlkDevAdd(bd,-9223372036854775808,0,0);",st))
    bits|=4;
  if (ATA_NOP==0 && ATA_DEV_RST==8 && ATA_PACKET==0xA0 && ATA_ID_DEV==0xEC)
    bits|=8;
  if (ATA_READ_NATIVE_MAX==0xF8 && ATA_READ_NATIVE_MAX_EXT==0x27 &&
      ATA_SET_MAX==0xF9 && ATA_SET_MAX_EXT==0x37)
    bits|=16;
  if (ATA_READ_MULTI==0xC4 && ATA_READ_MULTI_EXT==0x29 &&
      ATA_WRITE_MULTI==0xC5 && ATA_WRITE_MULTI_EXT==0x39)
    bits|=32;
  if (ATAS_ERR==1 && ATAS_DRQ==8 && ATAS_DF==32 && ATAS_DRDY==64 && ATAS_BSY==128)
    bits|=64;
  if (ATAR0_DATA==0 && ATAR0_FEAT==1 && ATAR0_NSECT==2 && ATAR0_SECT==3 &&
      ATAR0_LCYL==4 && ATAR0_HCYL==5 && ATAR0_SEL==6 && ATAR0_STAT==7 &&
      ATAR0_CMD==7 && ATAR1_CTRL==2)
    bits|=128;
  if (sizeof(CATARep)==56 && CATARep.next==0 && CATARep.num==8 &&
      CATARep.type==16 && CATARep.base0==24 && CATARep.base1==32 &&
      CATARep.unit==40 && CATARep.irq==48)
    bits|=256;
  Free(st);
  DocDel(doc);
  return bits;
}
