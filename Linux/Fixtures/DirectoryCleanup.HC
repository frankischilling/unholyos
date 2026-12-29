CTask *cleanup_owner;
I64 cleanup_n,cleanup_pc[128][7];
U8 *cleanup_p[128];
Bool cleanup_add[128];

U0 CleanupAlloc(U8 *p)
{
  I64 i,j;
  if (Fs==cleanup_owner && cleanup_n<128) {
    j=cleanup_n++;
    cleanup_p[j]=p;
    cleanup_add[j]=TRUE;
    for (i=0;i<7;i++) cleanup_pc[j][i]=Caller(i);
  }
}

U0 CleanupFree(U8 *p)
{
  I64 i,j;
  if (Fs==cleanup_owner && cleanup_n<128) {
    j=cleanup_n++;
    cleanup_p[j]=p;
    cleanup_add[j]=FALSE;
    for (i=0;i<7;i++) cleanup_pc[j][i]=Caller(i);
  }
}

Bool CleanupSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(cleanup_pc[j][i],&off);
  return h && h->str && !StrCmp(h->str,name) && off>0;
}

I64 CleanupCases(Bool data)
{
  U8 *m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp=GetRSP;
  U8 *tree="DirTreeDel",*entry="DirEntryDel",*expected[12],*user[4];
  U8 *home=StrNew(blkdev.home_dir),*old=blkdev.home_dir,*cwd=NULL,*copy=NULL;
  I64 i,j,k,cnt=0,depth[12],bits=0,n=0;
  CDirEntry *e[4],*t;
  if (data) {
    tree="DirTreeDel2";
    entry="DirEntryDel2";
  }
  for (i=0;i<4;i++) {
    e[i]=t=CAlloc(sizeof(CDirEntry));
    t->full_name=StrNew("node");
    t->user_data=user[i]=StrNew("data");
  }
  e[2]->sub=e[1];
  e[1]->sub=e[0];
  e[2]->next=e[3];
  for (i=0;i<4;i++) {
    t=e[i];
    k=MaxI64(3-i,1);
    depth[n]=k;
    expected[n++]=t->full_name;
    if (data) {
      depth[n]=k;
      expected[n++]=user[i];
    }
    depth[n]=k;
    expected[n++]=t;
  }
  cleanup_n=0;
  cleanup_owner=Fs;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    ext[EXT_HEAPLOG_MALLOC]=&CleanupAlloc;
    ext[EXT_HEAPLOG_FREE]=&CleanupFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    DirTreeDel(NULL);
    DirTreeDel2(NULL);
    DirEntryDel(NULL);
    DirEntryDel2(NULL);
    if (data) DirTreeDel2(e[2]);
    else DirTreeDel(e[2]);
    cnt=cleanup_n;
    cwd=DirCur(Fs,adam_task);
    HomeSet("::/Kernel");
    copy=blkdev.home_dir;
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
  }
  POPFD
  cleanup_owner=NULL;
  if (!cnt) {
    DirTreeDel2(e[2]);
    Free(home);
    return 0;
  }
  if (cnt==n && sp==GetRSP) bits|=1;
  for (j=0;j<cnt && j<n;j++) {
    if (cleanup_add[j] || cleanup_p[j]!=expected[j] ||
        !CleanupSite(j,0,"CleanupFree") || !CleanupSite(j,1,"Free") ||
        !CleanupSite(j,2,entry)) break;
    for (k=0;k<depth[j];k++)
      if (!CleanupSite(j,k+3,tree)) break;
    if (k!=depth[j] || !CleanupSite(j,k+3,"CleanupCases")) break;
  }
  if (j==n) bits|=2;
  if (!data)
    for (i=0;i<4;i++) {
      if (StrCmp(user[i],"data")) break;
      Free(user[i]);
    }
  if (data || i==4) bits|=4;
  j=cnt;
  if (cwd && cleanup_p[j]==cwd && cleanup_add[j] &&
      CleanupSite(j,0,"CleanupAlloc") && CleanupSite(j,1,"MAlloc") &&
      CleanupSite(j,2,"DirCur") && CleanupSite(j,3,"CleanupCases") &&
      MHeapCtrl(cwd)==adam_task->data_heap && !StrCmp(cwd+2,Fs->cur_dir))
    bits|=8;
  if (copy && !StrCmp(copy+2,"/Kernel") && MHeapCtrl(copy)==adam_task->data_heap)
    bits|=16;
  for (j=cnt+1;j<cleanup_n;j++)
    if (cleanup_p[j]==old && !cleanup_add[j] && CleanupSite(j,1,"Free") &&
        CleanupSite(j,2,"HomeSet") && CleanupSite(j,3,"CleanupCases")) break;
  if (j<cleanup_n) bits|=32;
  if (j+3==cleanup_n && cleanup_p[j+1]==copy && cleanup_add[j+1] &&
      CleanupSite(j+1,0,"CleanupAlloc") && CleanupSite(j+1,1,"MAlloc") &&
      CleanupSite(j+1,2,"StrNew") && CleanupSite(j+1,3,"AStrNew") &&
      CleanupSite(j+1,4,"HomeSet") && CleanupSite(j+1,5,"CleanupCases") &&
      !cleanup_add[j+2] && CleanupSite(j+2,1,"Free") && CleanupSite(j+2,2,"HomeSet"))
    bits|=64;
  if (copy) HomeSet(home);
  Free(home);Free(cwd);
  return bits;
}

U0 DirectoryCleanup()
{
  I64 a=CleanupCases(FALSE),b=CleanupCases(TRUE);
  "Directory cleanup %X %X DONE\n",a,b;
}

DirectoryCleanup;
