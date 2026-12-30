// Trace Terry A. Davis's Adam/Gr/GrDC.HC with the guest heap hooks.
CTask *dcf_owner;
I64 dcf_n,dcf_pc[16][4],dcf_arg[16][2];
U8 *dcf_ptr[16];
CDC *dcf_src;
Bool dcf_copy;

U0 DCFLog(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  CDC *a;
  if (!p || Fs!=dcf_owner || dcf_n>=16) return;
  j=dcf_n++;
  dcf_ptr[j]=p;
  for (i=0;i<4;i++)
    dcf_pc[j][i]=Caller(i+1);
  bp=*bp;
  dcf_arg[j][0]=bp[2];
  dcf_arg[j][1]=bp[3];
  if (dcf_src && j==4) {
    a=dcf_ptr[3];
    dcf_copy=a->body==dcf_src->body && a->r==dcf_src->r &&
      a->color==LTBLUE && a->win_task==Fs && a->mem_task==Fs;
  }
}

Bool DCFSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (!dcf_pc[j][i]) return FALSE;
  h=FunSegFind(dcf_pc[j][i],&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool DCFAlloc(I64 j,I64 size,U8 *name,Bool zero=FALSE,U8 *caller="DCFrames")
{
  return dcf_arg[j][0]==size && dcf_arg[j][1]==Fs &&
    DCFSite(j,0,"MAlloc") && (!zero || DCFSite(j,1,"CAlloc")) &&
    DCFSite(j,1+zero,name) && DCFSite(j,2+zero,caller);
}

Bool DCFFree(I64 j,I64 entry,U8 *name)
{
  return dcf_ptr[j]==dcf_ptr[entry] && dcf_arg[j][0]==dcf_ptr[j] &&
    DCFSite(j,0,"Free") && DCFSite(j,1,name) && DCFSite(j,2,"DCFrames");
}

U0 DCFrames()
{
  I64 bits=0;
  CDC *dc,*a;
  I32 *depth;
  U8 *sp=GetRSP,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  dcf_n=0;
  dcf_copy=FALSE;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    dcf_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=ext[EXT_HEAPLOG_FREE]=&DCFLog;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    dc=dcf_src=DCNew(11,3);
    dc->color=LTBLUE;
    a=DCAlias(dc);
    if (a!=dc && a->alias==dc && a->body==dc->body && a->r!=dc->r &&
        a->flags&DCF_ALIAS && a->color==BLACK && dc->color==LTBLUE)
      bits|=1;
    DCDel(a);
    depth=DCDepthBufAlloc(dc);
    depth[0]=depth[47]=0;
    depth=DCDepthBufAlloc(dc);
    if (depth==dc->depth_buf && depth[0]==I32_MAX && depth[47]==I32_MAX)
      bits|=2;
    DCDel(dc);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    dcf_owner=NULL;
  }
  POPFD
  if (dcf_n==14 && sp==GetRSP) bits|=4;
  if (DCFAlloc(0,sizeof(CDC),"DCNew",TRUE) &&
      DCFAlloc(1,48,"DCNew",TRUE) && DCFAlloc(2,128,"DCNew")) bits|=8;
  if (DCFAlloc(3,sizeof(CDC),"DCAlias") && DCFAlloc(4,128,"DCAlias"))
    bits|=16;
  if (dcf_copy) bits|=32;
  if (DCFFree(5,4,"DCDel") && DCFFree(6,3,"DCDel")) bits|=64;
  if (DCFAlloc(7,192,"DCDepthBufAlloc") && DCFFree(8,7,"DCDepthBufAlloc") &&
      DCFAlloc(9,192,"DCDepthBufAlloc")) bits|=128;
  if (DCFFree(10,2,"DCDel") && DCFFree(11,1,"DCDel") &&
      DCFFree(12,9,"DCDel") && DCFFree(13,0,"DCDel")) bits|=256;
  dc=DCNew(0x10000000B,0x100000003,,TRUE);
  if (dc && dc->width==11 && dc->width_internal==16 && dc->height==3 &&
      !dc->body && dc->flags&DCF_DONT_DRAW) bits|=512;
  DCDel(dc);
  "DC frames %X DONE\n",bits;
}

DCFrames;

Bool DCFCopySite(I64 j,I64 size,U8 *name)
{
  return dcf_arg[j][0]==size && dcf_arg[j][1]==Fs &&
    DCFSite(j,0,"MAlloc") && DCFSite(j,1,name) && DCFSite(j,2,"DCCopy") &&
    DCFSite(j,3,"DCCopyFrames");
}

U0 DCCopyFrames()
{
  CDC *dc=DCNew(11,3),*copy=NULL;
  I64 bits=0,*ident=NULL,*product=NULL;
  U8 *sp=GetRSP,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  DCDepthBufAlloc(dc);
  dc->body[47]=0xA5;
  dc->depth_buf[47]=37;
  dcf_n=0;
  dcf_src=NULL;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    dcf_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&DCFLog;
    ext[EXT_HEAPLOG_FREE]=NULL;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    copy=DCCopy(dc,Fs);
    ident=Mat4x4IdentNew(Fs);
    product=Mat4x4MulMat4x4New(ident,copy->r,Fs);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    dcf_owner=NULL;
  }
  POPFD
  if (copy && dcf_n==6 && sp==GetRSP) bits|=1;
  if (copy && copy->mem_task==Fs && copy->r!=dc->r &&
      copy->body!=dc->body && copy->body[47]==0xA5 &&
      copy->depth_buf!=dc->depth_buf && copy->depth_buf[47]==37 &&
      !MemCmp(product,dc->r,128)) bits|=2;
  if (DCFCopySite(0,MSize(dc),"MAllocIdent") &&
      DCFCopySite(2,MSize(dc->body),"MAllocIdent") &&
      DCFCopySite(3,MSize(dc->depth_buf),"MAllocIdent")) bits|=4;
  if (DCFCopySite(1,128,"Mat4x4New")) bits|=8;
  if (DCFAlloc(4,128,"Mat4x4IdentNew",FALSE,"DCCopyFrames")) bits|=16;
  if (DCFAlloc(5,128,"Mat4x4MulMat4x4New",FALSE,"DCCopyFrames")) bits|=32;
  Free(product);
  Free(ident);
  DCDel(copy);
  DCDel(dc);
  "DC copy frames %X DONE\n",bits;
}

DCCopyFrames;
