// Terry A. Davis's FileSysRedSea.HC, FileSysFAT.HC and DskCDDVD.HC.
// Run each initializer on a private copy of a RAM device.
I64 init_state,init_locks,init_calls,init_frames;

Bool InitSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *h;
  if (!pc) return FALSE;
  h=FunSegFind(pc,&off);
  return h && ChkPtr(h) && h->str && ChkPtr(h->str) &&
         off>0 && !StrCmp(h->str,name);
}

Bool InitStack(CDrv *dv,I64 mode)
{
  I64 i,*bp=Fs->except_rbp;
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (InitSite(bp[1],"InitOne")) {
      bp=*bp;
      return bp && ChkPtr(bp) && bp[2]==dv && bp[3]==mode &&
             i+1<TASK_EXCEPT_CALLERS && bp[1]==Fs->except_callers[i+1] &&
             InitSite(bp[1],"InitCalls");
    }
    bp=*bp;
  }
  return FALSE;
}

Bool InitSites(I64 q)
{
  U8 **p=Fs->except_callers;
  if (q==5 || q==18) {
    if (!InitSite(*p++,"DrvChk") || !InitSite(*p++,"DrvLock"))
      return FALSE;
  } else if (q==11 || q==19) {
    if (!InitSite(*p++,"BlkDevChk") || !InitSite(*p++,"BlkDevLock") ||
        !InitSite(*p++,"DrvLock")) return FALSE;
  } else if (q==1 || q==2 || 6<=q<=8 || q==14) {
    if (!InitSite(*p++,"BlkRead")) return FALSE;
    if ((q==2 || q==7 || q==14) && !InitSite(*p++,"DrvFATBlkAlloc"))
      return FALSE;
  }
  if ((q<6 || q==13 || q==14) && !InitSite(*p++,"RedSeaInit")) return FALSE;
  if (6<=q<12 && !InitSite(*p++,"FAT32Init")) return FALSE;
  if (q>=12 && !InitSite(*p++,"ISOInit")) return FALSE;
  return InitSite(*p++,"InitOne") && InitSite(*p,"InitCalls");
}

Bool InitState(CDrv *dv,I64 q)
{
  I64 size=8195,info=90,fs=FSt_ISO9660,root=0;
  if (q==1 || q==6) size=0;
  if (q==6) fs=FSt_FAT32;
  if (q==0 || q==1 || q==5 || q==6 || q==11)
    return dv->fs_type==fs && dv->size==size && dv->drv_offset==88 &&
           dv->root_clus==19 && dv->data_area==17 && dv->spc==3 &&
           dv->fat1==7 && dv->fat2==8 && dv->file_system_info_sect==5 &&
           dv->cur_fat_blk_num==13 && dv->fat_blk_dirty==3 && !dv->cur_fat_blk && !dv->fis;
  if (12<=q<=14 || q==16 || q>=18) {
    if (q==12) size=36;
    if (q==13) size=392;
    if (q==14) size=1;
    if (q==16) { size=480; root=25; }
    if (dv->size!=size || dv->fs_type!=FSt_ISO9660 || dv->root_clus!=root ||
        dv->drv_offset || dv->bd->drv_offset || dv->data_area || dv->spc!=4 ||
        dv->file_system_info_sect!=5 || dv->fis) return FALSE;
    if (q==14)
      return dv->fat1==89 && dv->fat2==89 && dv->cur_fat_blk &&
             !dv->cur_fat_blk_num && !dv->fat_blk_dirty;
    return dv->fat1==7 && dv->fat2==8 && !dv->cur_fat_blk &&
           dv->cur_fat_blk_num==13 && dv->fat_blk_dirty==3;
  }
  if (!dv->cur_fat_blk || dv->cur_fat_blk_num || dv->fat_blk_dirty ||
      dv->drv_offset!=88 || dv->bd->drv_offset!=88) return FALSE;
  if (7<=q<=10) {
    if (q==7) size=3;
    if (q==8) info=8283;
    if (q==10) info=88;
    if (dv->fs_type!=FSt_FAT32 || dv->size!=size || dv->spc!=2 ||
        dv->fat1!=91 || dv->fat2!=103 || dv->data_area!=111 ||
        dv->root_clus!=47 || dv->file_system_info_sect!=info) return FALSE;
    if (q==7) return !dv->fis;
    return dv->fis && *dv->cur_fat_blk==125 &&
          (q==8 || !MemCmp(dv->fis,dv->bd->RAM_dsk+info*BLK_SIZE,BLK_SIZE));
  }
  if (q==2) size=1;
  if (q!=2 && q!=3) size=384;
  return dv->fs_type==FSt_REDSEA && dv->size==size && dv->root_clus==91 &&
         dv->data_area==90 && dv->spc==1 && dv->fat1==89 && dv->fat2==89 &&
         dv->file_system_info_sect==5 && !dv->fis && (q==2 || *dv->cur_fat_blk==118) &&
         (q<12 || dv->bd->max_blk==479);
}

U0 InitOne(CDrv *dv,I64 mode)
{
  I64 noreg error=0,res=0;
  I64 q=mode>>1,n,swaps,code='Drv',yields=2;
  I64 dev=dv->bd->bd_signature,drv=dv->dv_signature;
  CBlkDev *bd=dv->bd;
  U0 (*init)(CDrv *);
  Bool (*image)(CDrv *,I64);
  U8 *stk=GetRSP;
  CDoc *doc;
  Bool restore=FALSE;
  if (q<6) init=&RedSeaInit;
  else init=&FAT32Init;
  image=&ISOInit;
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  if (mode&1) DrvLock(dv);
  if (q==5 || q==18) dv->dv_signature=0;
  if (q==11 || q==19) bd->bd_signature=0;
  if (q==3 || q==4 || q==9 || q==10 || 15<=q<=17)
    code=0;
  if (q==11 || q==19) code='BlkDev';
  if (mode&1 || q==5 || q==11 || q>=18) yields=0;
  if (code && Fs!=adam_task && !IsSingleUser) yields++;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  try {
    if (q<12) (*init)(dv);
    else res=(*image)(dv,29);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
    if (error==code && InitSites(q)) {
      Bts(&init_calls,mode);
      if (InitStack(dv,mode)) Bts(&init_frames,mode);
    }
  }
  swaps=Fs->swap_cnter-n;
  POPFD
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  dv->dv_signature=drv;
  bd->bd_signature=dev;
  if (!code && !error && res==(q>=15)) {
    Bts(&init_calls,mode);
    if (GetRSP==stk) Bts(&init_frames,mode);
  }
  if (error==code && InitState(dv,q)) Bts(&init_state,mode);
  if (error==code && GetRSP==stk && swaps==yields &&
      (mode&1 && dv->owning_task==Fs && bd->owning_task==Fs ||
       !(mode&1) && !dv->owning_task && !bd->owning_task))
    Bts(&init_locks,mode);
  if (mode&1) DrvUnlock(dv);
}

U0 InitCalls()
{
  I64 mode,q;
  CDrv *src=Let2Drv('B'),dv;
  CBlkDev bd;
  U8 *mem=CAlloc(8300*BLK_SIZE);
  CRedSeaBoot *red;
  CFAT32Boot *fat;
  CISOPriDesc *iso;
  init_state=init_locks=init_calls=init_frames=0;
  // Even calls take both locks. Odd calls inherit them.
  // Cases 0-5 use RedSea, 6-11 use FAT32 and 12-19 scan a DVD.
  for (mode=0;mode<40;mode++) {
    q=mode>>1;
    MemCpy(&dv,src,sizeof(CDrv));
    MemCpy(&bd,src->bd,sizeof(CBlkDev));
    dv.bd=&bd;
    dv.fis=dv.cur_fat_blk=dv.next_free=dv.last_free=NULL;
    dv.size=8195;
    dv.fs_type=FSt_ISO9660;
    dv.data_area=17;
    dv.root_clus=19;
    dv.fat1=7;
    dv.fat2=8;
    dv.spc=3;
    dv.file_system_info_sect=5;
    dv.cur_fat_blk_num=13;
    dv.fat_blk_dirty=3;
    dv.drv_offset=bd.drv_offset=88;
    bd.flags=BDF_INITIALIZED;
    bd.max_blk=8299;
    bd.RAM_dsk=mem;
    bd.blk_size=BLK_SIZE;
    MemSet(mem,0,BLK_SIZE*128);
    if (q==1 || q==6) dv.size=0;
    if (6<=q<12) {
      fat=mem+88*BLK_SIZE;
      fat->reserved_sects=3;
      if (q==7) dv.size=3;
      fat->sects_per_fat=12;
      fat->sects_per_clus=2;
      fat->file_system_info_sect=2;
      if (q==8) fat->file_system_info_sect=8195;
      fat->root_clus=47;
      if (q==10) fat->file_system_info_sect=0;
      mem[91*BLK_SIZE]=125;
      mem[90*BLK_SIZE]=37;
    } else {
      red=mem+88*BLK_SIZE;
      if (q!=0 && q!=13) red->signature=MBR_PT_REDSEA;
      red->signature2=0xAA55;
      red->bitmap_sects=2;
      red->root_clus=91;
      red->sects=384;
      if (q==2 || q==14) red->sects=1;
      if (q==3) red->sects=8195;
      mem[89*BLK_SIZE]=118;
    }
    if (q>=12) {
      bd.blk_size=DVD_BLK_SIZE;
      iso=mem+7*DVD_BLK_SIZE;
      MemCpy(iso->id,"CD001",5);
      iso->type=ISOT_BOOT_RECORD;
      iso=mem+8*DVD_BLK_SIZE;
      MemCpy(iso->id,"CD001",5);
      iso->type=ISOT_SUPPLEMENTARY_DESC;
      iso->vol_space_size.little=120;
      if (q==12) iso->type=ISOT_TERMINATOR;
      if (q!=16) StrCpy(iso->publisher_id,"TempleOS RedSea");
      iso->root_dir_record.loc.little=25;
      if (q==17) bd.max_blk=383;
    }
    InitOne(&dv,mode);
    Free(dv.cur_fat_blk);
    Free(dv.fis);
  }
  Free(mem);
  "Init calls %X %X %X %X DONE\n",init_state,init_locks,init_calls,init_frames;
}
InitCalls;
