U0 HDBootProbe()
{
  CDrv *drive=Let2Drv(':');
  CBlkDev *disk=drive->bd;
  "IDE BOOT %d %c %d %X %X %d\n",sys_boot_src.u16[0],
        blkdev.boot_drv_let,disk->type,disk->base0,disk->base1,disk->unit;
  "IDE VOLUME %d %X %X\n",drive->fs_type,drive->drv_offset,drive->size;
  "IDE INSTALL %X %X %d\n",blkdev.ins_base0,blkdev.ins_base1,blkdev.ins_unit;
  "IDE END\n";
}
HDBootProbe;
