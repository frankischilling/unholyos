// Packed records and packet entry from Terry A. Davis's Kernel/KernelA.HH
// and Kernel/BlkDev/DskATA.HC.
I64 ATATrackFields()
{
  CPatchTableAbsAddr p;
  CAP16BitInit ap;
  CATAPITrack tr;
  CHashClass *c=HashFind("CATAPITrack",Fs->hash_table,HTT_CLASS);
  CMemberLst *m;
  I64 bits=0,n=0;
  p.abs_addres_cnt=1;
  p.abs_addres[0]=0xABCDEF01;
  if (sizeof(p)==10 && offset(CPatchTableAbsAddr.abs_addres_cnt)==1 &&
        (&p)(U8 *)[6]==1 && p.abs_addres[p.abs_addres_cnt-1]==0xABCDEF01) bits|=1;
  ap.ap_gdt_ptr.limit=0x1234;
  ap.ap_gdt_ptr.base=0x5678;
  if (sizeof(ap)==14 && (&ap)(U8 *)[4]==0x34 && (&ap)(U8 *)[6]==0x78) bits|=2;
  tr.fixed_packet_size=11;
  tr.rzone_end=42;
  if (sizeof(tr)==48 && tr.blocking_factor==11 && tr.track_size==42 &&
        offset(CATAPITrack.misc1)==5 && offset(CATAPITrack.last_layer_jmp)==44) bits|=4;
  for (m=c->member_lst_and_root;m;m=m->next)
    if (!StrCmp(m->str,"reserved")) {
      n++;
      if (m->offset==4 && m->size==1) bits|=8;
      if (m->offset==34 && m->size==2) bits|=16;
    }
  if (n==2 && offset(CATAPITrack.reserved)==4) bits|=32;
  return bits;
}

I64 ATATrackRead()
{
  CBlkDev *bd=Let2BlkDev('T');
  CHashExport *e=HashFind("ATAPIReadTrackInfo",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  CATAPITrack tr,*r,*(*read)(CBlkDev *,I64);
  U0 (*cmd)(CBlkDev *,U8);
  Bool (*pkt)(CBlkDev *,F64,...),(*res)(CBlkDev *,F64,U8 *,I64,I64,Bool);
  I64 bits=0;
  U8 *stk=GetRSP;
  read=&ATAPIReadTrackInfo;
  cmd=&ATACmd;
  pkt=&ATAPIWritePktWord;
  res=&ATAGetRes;
  if (e && e->type&HTF_IMM && e->val==&ATAPIReadTrackInfo &&
        !HashFind("ATAPIReadTrackInfo",Fs->hash_table,HTT_FUN)) bits|=1;
  // The original waits indefinitely for DRQ. Check for command support first.
  BlkDevLock(bd);
  OutU8(bd->base0+ATAR0_SEL,0xE0|bd->unit<<4);
  OutU8(bd->base0+ATAR0_LCYL,sizeof(tr));
  OutU8(bd->base0+ATAR0_HCYL,0);
  (*cmd)(bd,ATA_PACKET);
  if ((*pkt)(bd,tS+1.0,0x5200,0,16,0,0x3000,0) &&
        (*res)(bd,tS+0.25,&tr,sizeof(tr),0,TRUE)) {
    r=(*read)(bd,16);
    "ATAPI data phase\n";
    if (r && !MemCmp(&tr,r,sizeof(tr))) bits|=2;
    Free(r);
  } else if (InU8(bd->base0+ATAR0_STAT)&ATAS_ERR) {
    "ATAPI rejected\n";
    bits|=2;
  }
  if (!BlkDevLock(bd)) bits|=4;
  BlkDevUnlock(bd);
  if (GetRSP==stk) bits|=8;
  return bits;
}

"ATA track %X %X DONE\n",ATATrackFields,ATATrackRead;
