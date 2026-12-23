// Connect Terry A. Davis's DskCFile.HC to the ISO1 reader in this terminal.
// These tests open absolute names in the root of the supplementary volume.
Bool ISO1FindRoot(U8 *path,CDirEntry *de,I64 flags)
{
  CDrv *dv=Let2Drv(*path);
  if (!ISO1FileFind(dv,dv->root_clus,path+3,de,flags))
    return FALSE;
  de->full_name=StrNew(path);
  return TRUE;
}

// DskCluster.HC uses linear optical sectors for both operations.
I64 ISO1NextTest(CDrv *dv,I64 c,I64 cnt=1)
{
  DrvChk(dv);
  if (cnt>0) c+=cnt;
  return c;
}
I64 ISO1BlockTest(CDrv *dv,I64 c)
{
  return dv->data_area+c*dv->spc;
}
#define FileFind ISO1FindRoot
#define ClusNumNext ISO1NextTest
#define Clus2Blk ISO1BlockTest
#define FSize ISO1Size
#define FOpen ISO1Open
#define FClose ISO1Close
#define FSetClus ISO1SetClus
#define FBlkRead ISO1BlkRead
#define FBlkWrite ISO1BlkWrite
