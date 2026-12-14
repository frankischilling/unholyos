// Terry A. Davis's Kernel/BlkDev/FileSysFAT.HC reads 13+12 low bytes.
// Expand the two slots of a new file to a 255-character name in SUB.
I64 FatNameDelete(CDrv *dv,U8 *buf)
{
  U8 *path="C:/SUB/LongNameExample.txt",*name="C:/SUB/LongNameExampAAAAAAAAAAAA";
  U8 *ld=buf+21*32,*p;
  static U8 offsets[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
  I64 i,j,res=0;
  if (!FileWrite(path,"data",4)) return 0;
  ClusRead(dv,buf,3,1);
  if (buf[96]!=0x42 || buf[128]!=1 || buf[192]) return 0;
  MemCpy(ld,buf+96,96);
  *ld=2;
  for (i=0;i<13;i++)
    ld[offsets[i]](U16)='A';
  for (i=3;i<=20;i++) {
    p=ld-(i-2)*32;
    MemCpy(p,ld,32);
    *p=i;
  }
  *p=0x54;
  p[offsets[8]](U16)=0;
  for (j=9;j<13;j++)
    p[offsets[j]](U16)=0xFFFF;
  ClusWrite(dv,buf,3,1);
  if (FileFind(name) && !FileFind(path)) res|=256;
  if (Del(name) && !FileFind(name)) {
    ClusRead(dv,buf,3,1);
    for (i=3;i<24 && buf[i*32]==0xE5;i++);
    if (i==24 && !buf[24*32] && FileFind("C:/SUB/NEST.TXT")) res|=512;
  }
  return res;
}

// The last entry in root cluster 2 precedes slot one in cluster 9.
U0 Fat32NamesProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CDirEntry de;
  U8 *original=MAlloc(2*BLK_SIZE),*buf=MAlloc(2*BLK_SIZE),*ld,*data;
  U8 *name="C:/LongNameExample.txtABCDEF",*alias="C:/LONGNA~1.TXT";
  I64 flags,n,res=0;
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->root_clus!=2 || dv->spc!=2 ||
      ClusRead(dv,original,2,1)!=9) goto done;
  MemCpy(buf,original,2*BLK_SIZE);
  ld=buf+2*BLK_SIZE-32;
  if (*ld!=0x42 || ld[11]!=0x0F || ld[-32]!=0xE5) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~BDF_READ_ONLY;
  // Extend "le.txt" to a full second slot.
  ld(U16 *)[8]='A'; ld(U16 *)[9]='B'; ld(U16 *)[10]='C';
  ld(U16 *)[11]='D'; ld(U16 *)[12]='E'; ld(U16 *)[14]='F';
  ld(U16 *)[15]=0;
  ClusWrite(dv,buf,2,1);
  if (FileFind(name) && !FileFind(alias)) res|=1;
  ld[30]='G';
  ClusWrite(dv,buf,2,1);
  if (FileFind(name,&de)) {
    if (de.clus==11 && !StrCmp(de.name,name+3) && !FileFind(alias) &&
        !FileFind("C:/LongNameExample.txtABCDEFG")) res|=2;
    Free(de.full_name);
  }
  data=FileRead(name,&n);
  if (data && n==333 && *data==3 && !data[n]) res|=4;
  Free(data);
  ld[30]=0;
  ld[17]=1;
  ClusWrite(dv,buf,2,1);
  if (FileFind(name) && !FileFind(alias)) res|=8;
  ld[16]=0;
  ClusWrite(dv,buf,2,1);
  if (FileFind("C:/LongNameExample.txt") && !FileFind(alias)) res|=16;
  ld[16]='A';
  ld[17]=0;
  ld[30]='G';
  MemCpy(ld-32,ld,32);
  ld[-32]=0x43;
  *ld=2;
  ClusWrite(dv,buf,2,1);
  if (FileFind(name) && !FileFind(alias)) res|=32;
  ld[13]^=1;
  ClusWrite(dv,buf,2,1);
  if (!FileFind(name) && FileFind(alias)) res|=64;
  ClusWrite(dv,original,2,1);
  res|=FatNameDelete(dv,buf);
  dv->bd->flags=flags;
  if (FileFind("C:/LongNameExample.txt") && !FileFind(name) &&
      !FileFind(alias)) res|=128;
done:
  Free(buf);
  Free(original);
  "FAT32 names %X DONE\n",res;
}
Fat32NamesProbe;
