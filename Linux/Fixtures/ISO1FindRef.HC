// Declarations for Terry A. Davis's Kernel/BlkDev/FileSysISO.HC.
#define ISO1_BASE_YEAR 1900
#define ISO1_ATTR_DIR 2
#ifndef ISO1_NATIVE
class CISO1Date {U8 year,mon,day,hour,min,sec,sec100;};
class CISO1DirEntry
{
  U8 len,ext_attr_len;
  CPalindromeU32 loc,size;
  CISO1Date date;
  U8 flags,interleave,gap;
  CPalindromeU16 vol_seq_num;
  U8 name_len,name;
};
#endif

#ifdef ISO1_NATIVE
extern U0 Date2ISO1(CISO1Date *dst,CDate cdt);
extern CDate ISO1DateStruct2CDate(CISO1Date *dt);
extern Bool ISO1FromName(U8 *dst,U8 *src);
extern Bool ISO1CDirFill(CDirEntry *tmpde,CISO1DirEntry *de);
extern Bool ISO1FileFind(CDrv *dv,I64 cur_dir_clus,U8 *name,
                        CDirEntry *_res,I64 fuf_flags=0);
extern U8 *ISO1FileRead(CDrv *dv,U8 *cur_dir,U8 *filename,I64 *_size,I64 *_attr);
extern Bool ISO1Cd(U8 *name,I64 cur_dir_clus);
extern CDirEntry *ISO1FilesFind(U8 *files_find_mask,I64 fuf_flags,CDirEntry *parent=NULL);
#else
// ISO case from Kernel/BlkDev/DskCluster.HC::RClustersBlks.
I64 ISO1BlkReadTest(CDrv *dv,U8 *buf,I64 c,I64 blks)
{
  if (blks>0) {
    BlkRead(dv,buf,dv->data_area+c*dv->spc,blks);
    c+=(blks+dv->spc-1)/dv->spc;
  }
  return c;
}
I64 ISO1ReadTest(CDrv *dv,U8 *buf,I64 c,I64 cnt)
{
  return ISO1BlkReadTest(dv,buf,c,cnt*dv->spc);
}
#define ClusRead ISO1ReadTest
#define ClusBlkRead ISO1BlkReadTest
#endif
