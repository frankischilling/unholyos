// DskAddDev.HC leaves i at DRVS_NUM before streaming the mount document.
// The same compiled loop must choose a different B size on the next boot.
Bool MountDVD()
{
  U8 *mount=
    "if (i!=DRVS_NUM) return;\n"
    "for (i=0;i<2;i++) {\n"
    "  bd=BlkDevNextFreeSlot('A'+i,BDT_RAM);\n"
    "  if (!i) {\n"
    "    bd->RAM_dsk=0x4000000;\n"
    "    bd->max_blk=2047;\n"
    "  } else if (BIOSTotalMem>0x30000000)\n"
    "    bd->max_blk=0x1FFFF;\n"
    "  else\n"
    "    bd->max_blk=0xFFFF;\n"
    "  bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n"
    "  BlkDevAdd(bd,,FALSE,FALSE);\n"
    "}\n"
    "bd=BlkDevNextFreeSlot(blkdev.boot_drv_let,BDT_ATAPI);\n"
    "bd->base0=0x177-ATAR0_CMD;\n"
    "BlkDevAdd(bd,,FALSE,FALSE);\n"
    "Drv(':');\n"
    "bd=BlkDevNextFreeSlot('M',BDT_ISO_FILE_READ);\n"
    "bd->file_dsk_name=AStrNew(\"T:/Probe.ISO.C\");\n"
    "bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;\n"
    "BlkDevAdd(bd,,FALSE,FALSE);\n";
  return NativeDistroDVD("TB\n2048\nTs0x170\n0\nREAL_CACHE*LAYOUT_LARGE\n\n",mount);
}

I64 MountImage(U8 *image,U8 *text)
{
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*pack)(U8 *,U8 *,CKCfg *,CHeapCtrl *);
  CKCfg c;
  I64 status;
  if (!entry) return -1;
  pack=entry->val;
  MemSet(&c,0,sizeof(CKCfg));
  c.boot_drv_let='T';
  c.home_dir="::/Home";
  c.dsk_cache_size_exp="Scale2Mem(0,16384)+512";
  c.add_dev=DocNew;
  DocPrint(c.add_dev,"%s",text);
  status=(*pack)("T:/0000Boot/0000Kernel.BIN.C",image,&c,Fs->data_heap);
  DocDel(c.add_dev);
  return status;
}

I64 MountPack()
{
  U8 *image="B:/Mount.BIN.C",*copy="B:/Other.BIN.C";
  U8 *src="bd=BlkDevNextFreeSlot('T',5);bd->unit=0;\nGetBaseUnit(bd);\n"
          "BlkDevAdd(bd,-9223372036854775808,0,1);\n"
          "if (bd->base0) i=Let2BlkDevType('T');\n";
  U8 *buf=CAlloc(2601),*large;
  CCmpCtrl *cc=Fs->last_cc;
  CExcept *first=Fs->next_except,*last=Fs->last_except;
  I64 bits=0,i,data,code;
  Bool old=Silent(TRUE);
  MemSet(buf,'x',2600);
  large=MStrPrint("bd->file_dsk_name=AStrNew(\"%s\");",buf);
  if (!MountImage(image,src) && !MountImage(copy,src) && KernelBytesMatch(image,copy))
    bits|=1;
  if (MountImage(image,"if (")==10 && MountImage(image,"bd->no_such_field=1;")==10)
    bits|=2;
  if (MountImage(image,large)==10) bits|=4;
  if (KernelBytesMatch(image,copy)) bits|=8;
  // PrsStmt.HC accepts EOF in the outer block. Only compile this image.
  if (!MountImage(image,"while (i) {")) bits|=256;
  data=Fs->data_heap->used_u8s;
  code=Fs->code_heap->used_u8s;
  for (i=0;i<3;i++)
    if (MountImage(image,src) || MountImage(image,"if (")!=10)
      break;
  if (i==3 && Fs->last_cc==cc && Fs->next_except==first && Fs->last_except==last)
    bits|=16;
  if (!HashFind("KCfgMount",Fs->hash_table,HTT_FUN)) bits|=32;
  if (data==Fs->data_heap->used_u8s) bits|=64;
  if (code==Fs->code_heap->used_u8s) bits|=128;
  Silent(old);
  if (bits!=511)
    "Mount usage %X %d %d %d\n",bits,i,Fs->data_heap->used_u8s-data,Fs->code_heap->used_u8s-code;
  Free(buf);
  Free(large);
  Del(image,,,FALSE);
  Del(copy,,,FALSE);
  return bits;
}

"Packed mounts %X DONE\n",MountPack;
