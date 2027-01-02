// Check the lifetime of the two StrNew buffers in Terry A. Davis's
// Adam/DolDoc/DocLink.HC and the temporary filename in DocNew.HC.
CTask *dfe_task;
U8 *dfe_ptr[4],dfe_dir[64],dfe_base[64];
I64 dfe_n,dfe_pc[768][6],dfe_size[4],dfe_first,dfe_last;

U0 DfeRecord(U8 *p,I64 size)
{
  I64 i,j;
  if (Fs!=dfe_task || dfe_n>=768) return;
  j=dfe_n++;
  if (j<4) {
    dfe_size[j]=size;
    dfe_ptr[j]=p;
  } else if (size<0 && p) {
    if (!dfe_first && p==dfe_ptr[2]) {
      dfe_first=j;
      if (0<dfe_size[2]<64) MemCpy(dfe_dir,p,dfe_size[2]);
    }
    if (!dfe_last && p==dfe_ptr[3]) {
      dfe_last=j;
      if (0<dfe_size[3]<64) MemCpy(dfe_base,p,dfe_size[3]);
    }
  }
  for (i=0;i<6;i++) dfe_pc[j][i]=Caller(i+2);
}

U0 DfeAlloc(U8 *p)
{
  I64 *bp=GetRBP;
  bp=*bp;
  DfeRecord(p,bp[2]);
}

U0 DfeFree(U8 *p)
{
  DfeRecord(p,-1);
}

Bool DfeSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h;
  if (j<0 || j>=dfe_n) return FALSE;
  h=FunSegFind(dfe_pc[j][i],&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool DfeWalk(U8 *name,U8 *dir,U8 *base,I64 flags=0,Bool bad=FALSE,Bool absent=FALSE)
{
  I64 i,j,sp,old=Fs->border_src;
  I64 noreg line=99,res=-1,err=0;
  Bool silent=Bt(&Fs->display_flags,DISPLAYf_SILENT);
  Bool center=FALSE,collapse=FALSE;
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE];
  dfe_n=dfe_first=dfe_last=0;
  *dfe_dir=*dfe_base=0;
  sp=GetRSP;
  dfe_task=Fs;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&DfeAlloc;
  ext[EXT_HEAPLOG_FREE]=&DfeFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  try {
    res=DocFileEd(LK_FILE,name,NULL,&line,flags|EDF_BAIL);
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  POPFD
  dfe_task=NULL;
  if (sp!=GetRSP || old!=Fs->border_src ||
      silent!=Bt(&Fs->display_flags,DISPLAYf_SILENT) || dfe_n<4 || dfe_n>=768 ||
      dfe_size[1]!=sizeof(CExcept) || !DfeSite(1,0,"MAlloc") ||
      !DfeSite(1,1,"SysTry") || !DfeSite(1,2,"DocFileEd") ||
      !DfeSite(1,3,"DfeWalk")) return FALSE;
  for (i=2;i<=3;i++)
    if (!dfe_ptr[i] || dfe_size[i]!=StrLen(name)+1 || !DfeSite(i,0,"MAlloc") ||
        !DfeSite(i,1,"StrNew") || !DfeSite(i,2,"DocFileEd") ||
        !DfeSite(i,3,"DfeWalk")) return FALSE;
  if (absent)
    return err=='Drv' && line==99 && res==-1 && !dfe_first && !dfe_last;
  if (err || !dfe_first || dfe_last!=dfe_first+1 || StrCmp(dir,dfe_dir) ||
      StrCmp(base,dfe_base)) return FALSE;
  for (i=dfe_first;i<=dfe_last;i++)
    if (!DfeSite(i,0,"Free") || !DfeSite(i,1,"DocFileEd") ||
        !DfeSite(i,2,"DfeWalk")) return FALSE;
  j=dfe_n-2;
  if (!DfeSite(j,0,"Free") || !DfeSite(j,1,"SysUntry") ||
      !DfeSite(j,2,"DocFileEd") || !DfeSite(j,3,"DfeWalk")) return FALSE;
  if (bad) return dfe_n==8 && !res && line==99;
  for (i=j-3;i<j;i++)
    if (!DfeSite(i,0,"Free") || !DfeSite(i,1,"DocDel") ||
        !DfeSite(i,2,"DocFileEd") || !DfeSite(i,3,"DfeWalk")) return FALSE;
  for (i=dfe_last+1;i<j;i++)
    if (DfeSite(i,2,"DocRecalc") && DfeSite(i,4,"DocFileEd") &&
        DfeSite(i,5,"DfeWalk")) {
      if (DfeSite(i,3,"DocCenter")) center=TRUE;
      if (DfeSite(i,3,"DocCollapse")) collapse=TRUE;
    }
  return res==1 && line==1 && center && collapse==ToBool(flags);
}

U0 DfeAll()
{
  U8 *tmp=blkdev.tmp_filename,*name="B:/Dfe.DD";
  I64 bits=0;
  CBlkDev *bd;
  CDoc *doc;
  if (!Let2Drv('B',FALSE) && (bd=BlkDevNextFreeSlot('B',BDT_RAM))) {
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  blkdev.tmp_filename=NULL;
  doc=DocNew;
  blkdev.tmp_filename=tmp;
  if (!*doc->filename.name) bits|=1;
  DocDel(doc);
  blkdev.tmp_filename="B:/Temp.DD";
  doc=DocNew;
  blkdev.tmp_filename=tmp;
  if (!StrCmp(doc->filename.name,"B:/Temp.DD")) bits|=2;
  DocDel(doc);
  if (DfeWalk("Dir/a*.DD","Dir","a*.DD",,TRUE)) bits|=4;
  if (DfeWalk("no*name","","no*name",,TRUE)) bits|=8;
  if (FileWrite(name,"hello\n",6)>0) {
    if (DfeWalk(name,"B:","Dfe.DD")) bits|=16;
    if (DfeWalk(name,"B:","Dfe.DD",EDF_COLLAPSE)) bits|=32;
    if (DfeWalk(name,"B:","Dfe.DD",EDF_UNCOLLAPSE)) bits|=64;
    Del(name);
  }
  if (DfeWalk("Q:/Fail.DD","Q:","Fail.DD",0,FALSE,TRUE)) bits|=128;
  "File link frames %X DONE\n",bits;
}

DfeAll;
