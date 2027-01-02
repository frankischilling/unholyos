// Check the heap calls and the two queues in Terry A. Davis's
// Kernel/BlkDev/DskCache.HC. All block numbers below are cache keys.
CTask *cf_owner;
U8 *cf_ptr[8];
I64 cf_n,cf_size[8],cf_state[8],cf_pc[8][6];

U0 CfRecord(U8 *addr,I64 size)
{
  I64 i,j;
  if (Fs!=cf_owner || cf_n>=8) return;
  j=cf_n++;
  cf_size[j]=size;
  cf_ptr[j]=addr;
  cf_state[j]=ToBool(blkdev.cache_ctrl)+2*ToBool(blkdev.cache_base)+
              4*ToBool(blkdev.cache_hash_table)+8*Bt(&sys_semas[SEMA_DSK_CACHE],0);
  for (i=0;i<6;i++) cf_pc[j][i]=Caller(i+2);
}

U0 CfAlloc(U8 *addr)
{
  I64 *bp=GetRBP;
  bp=*bp;
  CfRecord(addr,bp[2]);
}

U0 CfFree(U8 *addr)
{
  CfRecord(addr,-1);
}

Bool CfSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool CfCall(I64 j,U8 *addr,I64 size,I64 state)
{
  I64 i=0;
  if (j>=cf_n || cf_ptr[j]!=addr || cf_size[j]!=size || cf_state[j]!=state)
    return FALSE;
  if (size<0) {
    if (!CfSite(cf_pc[j][i++],"Free")) return FALSE;
  } else {
    if (!CfSite(cf_pc[j][i++],"MAlloc")) return FALSE;
    if (j==3) {
      if (!CfSite(cf_pc[j][i++],"CAlloc") || !CfSite(cf_pc[j][i++],"ACAlloc"))
        return FALSE;
    } else if (!CfSite(cf_pc[j][i++],"AMAlloc")) return FALSE;
  }
  return CfSite(cf_pc[j][i++],"DskCacheInit") && CfSite(cf_pc[j][i],"CfReset");
}

Bool CfReset(I64 size)
{
  U0 (*init)(I64);
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE];
  CCacheBlk *base=blkdev.cache_base,*ctrl=blkdev.cache_ctrl,**table=blkdev.cache_hash_table;
  I64 state=8,old_size=blkdev.cache_size,sp;
  init=&DskCacheInit;
  if (base) state=15;
  cf_n=0;
  cf_owner=Fs;
  sp=GetRSP;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&CfAlloc;
  ext[EXT_HEAPLOG_FREE]=&CfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  (*init)(size);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  POPFD
  cf_owner=NULL;
  if (sp!=GetRSP || Bt(&sys_semas[SEMA_DSK_CACHE],0) ||
      !CfCall(0,ctrl,-1,state) || !CfCall(1,base,-1,state) ||
      !CfCall(2,table,-1,state)) return FALSE;
  if (size<0x2000)
    return cf_n==3 && !blkdev.cache_ctrl && !blkdev.cache_base &&
           !blkdev.cache_hash_table && blkdev.cache_size==old_size;
  return cf_n==6 && CfCall(3,blkdev.cache_ctrl,offset(CCacheBlk.body),state) &&
         CfCall(4,blkdev.cache_base,size,state|1) &&
         CfCall(5,blkdev.cache_hash_table,2*DSK_CACHE_HASH_SIZE*sizeof(U8 *),state|3);
}

Bool CfWindow(CDrv *dv,U8 *buf,I64 first,I64 count)
{
  U0 (*init)(I64);
  U0 (*add)(CDrv *,U8 *,I64,I64);
  CCacheBlk *(*find)(CDrv *,I64);
  CCacheBlk *ctrl,*tmp;
  I64 i,mode,n,b,order[40],pass=TRUE;
  init=&DskCacheInit;
  add=&DskCacheAdd;
  find=&DskCacheFind;
  PUSHFD
  CLI
  for (mode=0;mode<2;mode++) {
    (*init)(0x4000);
    n=blkdev.cache_size/BLK_SIZE;
    if (n>40 || n<1 || n>count) {pass=FALSE;break;}
    ctrl=blkdev.cache_ctrl;
    for (i=0;i<17;i++) (*add)(dv,buf,first+(i*7%17),1);
    (*add)(NULL,buf,first,1);
    (*add)(dv,buf,first+DSK_CACHE_HASH_SIZE,1);
    if (mode)
      (*add)(dv,buf,first,count);
    else
      for (i=0;i<count;i++) (*add)(dv,buf+i*BLK_SIZE,first+i,1);
    tmp=ctrl->last_lru;
    for (i=0;i<n;i++) {
      b=first+count-1-i;
      if (tmp==ctrl || tmp->blk!=b || tmp->dv!=dv || (*find)(dv,b)!=tmp ||
          tmp->last_lru->next_lru!=tmp || tmp->next_lru->last_lru!=tmp ||
          tmp->next_hash->last_hash!=tmp || tmp->last_hash->next_hash!=tmp ||
          MemCmp(&tmp->body,buf+(count-1-i)*BLK_SIZE,BLK_SIZE)) {
        pass=FALSE;
        break;
      }
      if (!mode) order[i]=tmp-blkdev.cache_base;
      else if (order[i]!=tmp-blkdev.cache_base) pass=FALSE;
      tmp=tmp->last_lru;
    }
    if (tmp!=ctrl || (*find)(dv,first+count-n-1) || (*find)(NULL,first) ||
        (*find)(dv,first+DSK_CACHE_HASH_SIZE)) pass=FALSE;
    if (!pass) break;
  }
  POPFD
  return pass;
}

U0 CacheFrames()
{
  I64 bits=0,i,old_size=blkdev.cache_size,bytes=0;
  U0 (*init)(I64);
  CDrv *dv=Let2Drv(':');
  U8 *buf=MAlloc(264*BLK_SIZE);
  init=&DskCacheInit;
  if (blkdev.cache_base) bytes=MSize(blkdev.cache_base);
  for (i=0;i<264*BLK_SIZE;i++) buf[i]=i*37+(i>>9)+(i>>17);
  (*init)(0);
  if (CfReset(0x4000)) bits|=1;
  if (CfReset(0x2000)) bits|=2;
  if (CfReset(0)) bits|=4;
  if (CfWindow(dv,buf,81,89)) bits|=8;
  if (CfWindow(dv,buf,0,90)) bits|=16;
  if (CfWindow(dv,buf,I64_MAX-11,91)) bits|=32;
  if (CfWindow(dv,buf,-74,264)) bits|=64;
  (*init)(bytes);
  if (!bytes) blkdev.cache_size=old_size;
  Free(buf);
  "Cache frames %X DONE\n",bits;
}

CacheFrames;
