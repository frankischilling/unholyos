// Terry A. Davis's Doc/Tips.DD and Kernel/BlkDev/DskBlkDev.HC.
// Use the same two buffers on each boot, within memory owned by Adam.
U0 RamDiskReboot()
{
  U8 *base=AMAlloc(0x1200000),*ram=(base(U64)+0xFFFFFF)&~0xFFFFFF;
  I64 i,letter,offset,size,valid=0,ids[2];
  CBlkDev *bd;
  CRedSeaBoot *boot;
  CDrv *dv;
  U8 *p,*s,*saved=DirCur;

  if (ram<base || ram+512*BLK_SIZE>base+MSize(base)) throw('Extent');
  for (i=0;i<2;i++) {
    letter=DrvNextFreeLet('A');
    bd=BlkDevNextFreeSlot(letter,BDT_RAM);
    offset=i*8;
    bd->max_blk=255;
    bd->drv_offset=offset;
    bd->init_root_dir_blks=3;
    bd->RAM_dsk=ram+i*256*BLK_SIZE;
    boot=bd->RAM_dsk+offset*BLK_SIZE;
    if (boot->signature==MBR_PT_REDSEA && boot->signature2==0xAA55)
      valid|=1<<i;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drive');
    dv=Fs->cur_dv;
    if (dv->bd!=bd || dv->fs_type!=FSt_REDSEA ||
        dv->size!=256-offset || dv->root_clus!=offset+2 ||
        boot->drv_offset!=offset || boot->sects!=dv->size ||
        boot->root_clus!=dv->root_clus) throw('Geometry');
    ids[i]=boot->unique_id;
    if (Bt(&valid,i)) {
      p=FileRead("Warm.DD",&size);
      if (!p || size!=9 || StrCmp(p,"Retained")) throw('Read');
      Free(p);
    } else if (FileFind("Warm.DD") || !FileWrite("Warm.DD","Retained",9))
      throw('Write');
    Cd(saved);
    BlkDevDel(bd);
  }
  Free(saved);
  s=MStrPrint("\nRAM reboot %d %X %X %X\n",valid,ram,ids[0],ids[1]);
  ProbeSerial(s);
  Free(s);
  if (!valid) {
    Sleep(400);
    Reboot;
  }
}
try RamDiskReboot;
catch {
  Fs->catch_except=TRUE;
  ProbeSerial("\nRAM reboot error\n");
}
