// Exercise DocSprite and Sprite from Terry A. Davis's Adam/Gr/GrSpritePlot.HC.
I64 dst_cnt,dst_len[48];
U8 *dst_pc[48][8];
CTask *dst_owner;

U0 DstNew(U8 *)
{
  I64 i,*bp=GetRBP,j=dst_cnt;
  if (Fs!=dst_owner || j>=48) return;
  bp=*bp;
  dst_len[j]=bp[2];
  for (i=0;i<8;i++) dst_pc[j][i]=Caller(i+1);
  dst_cnt++;
}

Bool DstSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j>=dst_cnt) return FALSE;
  h=FunSegFind(dst_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(name,h->str);
}

Bool DstTry(I64 m)
{
  I64 sp;
  I64 noreg err=0;
  Bool ok,locked;
  U8 sprite[3],*fmt=NULL;
  U8 *a=ext[EXT_HEAPLOG_MALLOC];
  CDoc *old=Fs->put_doc,*doc=DocNew;
  CDocEntry *e=NULL;
  CDocBin *b;
  sprite[0]=SPT_COLOR; sprite[1]=RED; sprite[2]=SPT_END;
  doc->cur_bin_num=37;
  if (m&1) fmt="$$SP,\"Rate 50%%\",BI=%d$$";
  if (m&2) DocLock(doc);
  Fs->put_doc=doc;
  dst_owner=Fs;
  dst_cnt=0;
  sp=GetRSP;
  try {
    ext[EXT_HEAPLOG_MALLOC]=&DstNew;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    if (m&4)
      e=Sprite(sprite,fmt);
    else
      e=DocSprite(doc,sprite,fmt);
  } catch {
    Fs->catch_except=TRUE;
    err=Fs->except_ch;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=a;
  sp=GetRSP-sp;
  Fs->put_doc=old;
  locked=DocUnlock(doc);
  ok=!err && !sp && locked==!!(m&2) && doc->cur_bin_num==38 &&
     e && e->bin_num==37 && (b=e->bin_data) && doc->bin_head.next==b &&
     doc->bin_head.last==b && b->size==3 && b->num==37 && b->use_cnt==1 &&
     b->data!=sprite && !MemCmp(b->data,sprite,3);
  ok=ok && dst_cnt==24+(m&1) && dst_len[0]==sizeof(CDocBin) && dst_len[1]==3 &&
     DstSite(0,0,"MAlloc") && DstSite(0,1,"CAlloc") && DstSite(0,2,"DocSprite") &&
     DstSite(1,1,"DocSprite") && DstSite(2,2,"MStrPrint") && DstSite(2,3,"DocSprite") &&
     DstSite(4,2,"DocPrint") && DstSite(4,3,"DocSprite");
  if (m&4)
    ok=ok && DstSite(0,3,"Sprite") && DstSite(0,4,"DstTry");
  else
    ok=ok && DstSite(0,3,"DstTry");
  if (m&1)
    ok=ok && b->tag && e->tag && b->tag!=e->tag && !StrCmp(b->tag,"Rate 50%") &&
       !StrCmp(e->tag,b->tag) && DstSite(24,1,"StrNew") && DstSite(24,2,"DocSprite");
  else
    ok=ok && !b->tag;
  DocDel(doc);
  return ok;
}

U0 SpriteDocFrames()
{
  I64 m,bits=0;
  for (m=0;m<8;m++)
    if (DstTry(m)) Bts(&bits,m);
  "\nSprite document %X DONE\n",bits;
}

SpriteDocFrames;
