// Use Terry A. Davis's two-stage loader on a fresh RAM volume.
#include "B:/NewOS.HC"

U8 *debug16_image,*new_os_image;
I64 debug16_size;
U0 SupplementalBoot()
{
  U0 (*fmt)(U8,Bool);
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur;
  I64 i;
  U64 digest=14695981039346656037;
  if (Cmp("B:/Dbg16Boot.HC",,"B:/Dbg16Boot.BIN.C"))
    throw('Dbg16');
  debug16_image=FileRead("B:/Dbg16Boot.BIN.C",&debug16_size);
  if (!debug16_image)
    throw('Dbg16');
  for (i=0;i<debug16_size;i++)
    digest=(digest^debug16_image[i])*1099511628211;
  if (DrvNextFreeLet('A')!='A')
    throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=1023;
  bd->drv_offset=0;
  bd->RAM_dsk=new_os_image=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A'))
    throw('Drive');
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM || bd->RAM_dsk!=new_os_image || dv->drv_offset)
    throw('RAM');
  fmt=&FAT32Fmt;
  (*fmt)('A',TRUE);
  if (dv->fs_type!=FSt_FAT32 || Let2Drv('A')!=dv)
    throw('FAT32');
  WriteKernel("A:/Kernel.BIN.C");
  InstallBoot('A');
  Cd(saved);
  Free(saved);
  BlkDevDel(bd);
  "Dbg16 size %d digest %X\n",debug16_size,digest;
  "NewOS offsets %X %X %X\n",S1_END-S1_START,S2_END-S2_START,*S1_DAP_BLK(U64 *);
  "Supplemental boot %X %X %X\n",debug16_image,&debug16_size,new_os_image;
}
SupplementalBoot;
