// Check the caller chain and wire layout from Terry A. Davis's ADskB.HC.
CTask *dt_owner;
I64 dt_allocs,dt_frees,dt_pc[7][7],dt_arg[7][5][2];
U8 *dt_addr[7];

U0 DTLog(I64 j,U8 *p)
{
  I64 i,*bp=GetRBP;
  dt_addr[j]=p;
  for (i=0;i<7;i++)
    dt_pc[j][i]=Caller(i+1);
  bp=*bp;
  for (i=0;i<5;i++) {
    if (!ChkPtr(bp) || !ChkPtr(*bp)) break;
    bp=*bp;
    dt_arg[j][i][0]=bp[2];
    dt_arg[j][i][1]=bp[3];
  }
}

U0 DTAlloc(U8 *p)
{
  if (Fs==dt_owner && dt_allocs<5)
    DTLog(dt_allocs++,p);
}

U0 DTFree(U8 *p)
{
  if (Fs==dt_owner && p && dt_frees<2)
    DTLog(5+dt_frees++,p);
}

Bool DTSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(dt_pc[j][i],&off);
  return h && off>0 && !StrCmp(h->str,name);
}

Bool DTRecord(I64 j,U8 *src,I64 depth,CDirEntry **slot)
{
  I64 i;
  if (!DTSite(j,1,"MAlloc") || !DTSite(j,2,"CAlloc") ||
      dt_arg[j][0][0]!=sizeof(CDirEntry) || dt_arg[j][0][1] ||
      dt_arg[j][1][0]!=sizeof(CDirEntry) || dt_arg[j][1][1] ||
      dt_arg[j][2][0]!=src || slot && dt_arg[j][2][1]!=slot)
    return FALSE;
  for (i=0;i<depth;i++)
    if (!DTSite(j,3+i,"DirTreeUnserialize2")) return FALSE;
  return DTSite(j,3+depth,"DirTreeUnserialize");
}

U0 DirTreeFrames()
{
  CDirEntry root[4],*tree=NULL,*child=NULL,*a[2];
  I64 bits=0,i,n=0,size=0;
  U8 *src=NULL,*sp=GetRSP,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  MemSet(root,0,sizeof(root));
  for (i=0;i<4;i++) {
    root[i].name[0]='A'+i;
    root[i].size=37+i;
    root[i].user_data=123;
  }
  root[0].attr=root[1].attr=RS_ATTR_DIR;
  root[0].sub=&root[1];
  root[1].sub=&root[2];
  root[0].next=&root[3];
  dt_allocs=dt_frees=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    dt_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&DTAlloc;
    ext[EXT_HEAPLOG_FREE]=&DTFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    src=DirTreeSerialize(root,&size);
    tree=DirTreeUnserialize(src);
    child=tree->sub;
    FOFlatten(tree,a,&n);
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    dt_owner=NULL;
  }
  POPFD
  if (src && size==263 && src[0]==1 && src[65]==1 && src[130]==1 &&
      !src[195] && !src[196] && src[197]==1 && !src[262]) bits|=1;
  if (n==2 && !a[0]->user_data && !a[1]->user_data &&
      !MemCmp(&a[0]->start,&root[2].start,CDIR_SIZE) &&
      !MemCmp(&a[1]->start,&root[3].start,CDIR_SIZE)) bits|=2;
  if (dt_allocs==5 && dt_addr[0]==src && dt_addr[1]==tree &&
      dt_addr[2]==child && dt_addr[3]==a[0] && dt_addr[4]==a[1]) bits|=4;
  if (DTSite(0,1,"MAlloc") && DTSite(0,2,"DirTreeSerialize") &&
      DTSite(0,3,"DirTreeFrames") && dt_arg[0][0][0]==size &&
      !dt_arg[0][0][1] && dt_arg[0][1][0]==root && dt_arg[0][1][1]==&size) bits|=8;
  if (DTRecord(1,src,1,NULL)) bits|=16;
  if (DTRecord(2,src+65,2,&tree->sub)) bits|=32;
  if (DTRecord(3,src+130,3,&child->sub)) bits|=64;
  if (DTRecord(4,src+197,2,&tree->next)) bits|=128;
  if (dt_frees==2 && dt_addr[5]==child && dt_addr[6]==tree) bits|=256;
  for (i=5;i<=6;i++)
    if (!DTSite(i,1,"Free") || !DTSite(i,2,"DirEntryDel") ||
        !DTSite(i,3,"FOFlatten") || dt_arg[i][0][0]!=dt_addr[i] ||
        dt_arg[i][1][0]!=dt_addr[i]) break;
  if (i==7 && DTSite(5,4,"FOFlatten") && DTSite(6,4,"DirTreeFrames")) bits|=512;
  while (n) DirEntryDel(a[--n]);
  Free(src);
  if (sp==GetRSP) bits|=1024;
  "Tree frames %X DONE\n",bits;
}

DirTreeFrames;
