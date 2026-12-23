// Compare both passes of Terry A. Davis's DVDFileCreate2 on a scratch FAT32 disk.
U0 ISOFileCreateProbe(CDrv *dv)
{
  CDirEntry root,sub,file;
  CCDVDUserData data,*d,*f;
  U8 *src="C:/PAY.BIN",*dst="C:/REC.BIN",*buf=MAlloc(7*DVD_BLK_SIZE);
  U8 p[64],q[64];
  CISO1DirEntry *a=p,*b=q,*e;
  CFile *out;
  I64 mask=0,flags=dv->bd->flags,cur=1,stage=-1,i;
  MemSet(&root,0,sizeof(CDirEntry));
  MemSet(&sub,0,sizeof(CDirEntry));
  MemSet(&file,0,sizeof(CDirEntry));
  MemSet(&data,0,sizeof(CCDVDUserData));
  root.attr=sub.attr=RS_ATTR_DIR;
  root.user_data=&data;
  root.sub=&sub;
  sub.sub=&file;
  root.full_name="C:/";
  sub.full_name="C:/SUB";
  file.full_name=src;
  StrCpy(sub.name,"AB");
  StrCpy(file.name,"XY");
  file.size=17;
  dv->bd->flags&=~BDF_READ_ONLY;
  MemSet(buf,0x46,DVD_BLK_SIZE);
  MemSet(buf+DVD_BLK_SIZE,0x47,BLK_SIZE);
  FileWrite(src,buf,DVD_BLK_SIZE+BLK_SIZE);
  MemSet(p,0x55,64);
  MemSet(q,0x66,64);
  if (sizeof(CISO1DirEntry)==34 && sizeof(CISO1Date)==7 &&
      DVDFileCreate2(NULL,&root,a,b,&cur,&root,FALSE,src,&stage)==1 &&
      cur==7 && stage==-1) mask|=1;
  d=sub.user_data;
  f=file.user_data;
  if (d && f && d->loc==3 && f->loc==1 && data.loc==5 &&
      data.short_dir_blks==1 && data.long_dir_blks==1) mask|=2;
  if (a->len==34 && a->name==1 && a->name_len==1 && !a->ext_attr_len &&
      a->interleave==0x55 && a->gap==0x55 && p[34]==0x55) mask|=4;
  if (b->name==0x66 && b->len==34 && b->name_len==1 &&
      b->loc.little==6 && b->size.little==2048 && b->flags==2) mask|=8;
  cur=11;
  if (DVDFileCreate2(NULL,&file,a,b,&cur,&root,FALSE,NULL,NULL)==2 &&
      a->name_len==2 && a->len==35 && !StrCmp(&a->name,"XY") &&
      !p[35] && p[36]==0x55) mask|=16;
  if (b->name_len==4 && b->len==37 && q[33]==0x66 && q[34]=='X' &&
      q[35]==0x66 && q[36]=='Y' && q[37]==0x66) mask|=32;
  cur=1;
  MemSet(buf,0x5A,7*DVD_BLK_SIZE);
  out=FOpen(dst,"w",28);
  FBlkWrite(out,buf,0,28);
  if (DVDFileCreate2(out,&root,a,b,&cur,&root,TRUE,src,&stage)==1 &&
      cur==7 && stage==1 && d==sub.user_data && f==file.user_data) mask|=64;
  FClose(out);
  MemSet(buf,0,7*DVD_BLK_SIZE);
  out=FOpen(dst,"r");
  if (FBlkRead(out,buf,0,28)) mask|=128;
  cur=1;
  if (DVDFileCreate2(out,&root,a,b,&cur,&root,TRUE,NULL,NULL)==1 &&
      cur==7 && out->fblk_num==28 && !(out->flags&FF_WRITE)) mask|=65536;
  FClose(out);
  if (*buf==0x5A && buf[2048]==0x46 && buf[4095]==0x46 &&
      buf[4096]==0x47 && buf[4607]==0x47) mask|=256;
  for (i=4608;i<6144;i++)
    if (buf[i]!=0x5A) break;
  if (i==6144) mask|=512;
  e=buf+6144;
  if (e->loc.little==3 && e->size.little==2048 && e->flags==2 &&
      e->len==34 && !e->name && e->vol_seq_num.big==256) mask|=1024;
  e=buf+6144+34;
  if (e->loc.little==5 && e->name==1 && e->size.little==2048) mask|=2048;
  e=buf+6144+68;
  if (e->loc.little==1 && e->size.little==17 && !e->flags &&
      e->len==35 && !StrCmp(&e->name,"XY")) mask|=4096;
  e=buf+8192+68;
  if (e->len==37 && e->name_len==4 && !e->name && e->size.little==17 &&
      buf[8294]=='X' && buf[8296]=='Y') mask|=8192;
  e=buf+10240+68;
  if (e->len==35 && e->loc.little==3 && e->flags==2 &&
      !StrCmp(&e->name,"AB")) mask|=16384;
  e=buf+12288+68;
  if (e->len==37 && e->loc.big==0x04000000 && e->flags==2 &&
      buf[12390]=='A' && buf[12392]=='B') mask|=32768;
  Free(f);
  Free(d);
  Free(buf);
  Del(src,,,FALSE);
  Del(dst,,,FALSE);
  dv->bd->flags=flags;
  "ISO create %X DONE\n",mask;
}

ISOFileCreateProbe(Let2Drv('C'));

// After the two special records, 45 primary or 36 Joliet names of
// eleven characters would fill a sector exactly.
U0 ISOFileBoundary(CDrv *dv)
{
  CDirEntry root,parent,*files=CAlloc(45*sizeof(CDirEntry)),*de;
  CCDVDUserData data,prev;
  U8 p[64],q[64],*dst="C:/EDGE.BIN",*buf;
  CISO1DirEntry *e;
  I64 flags=dv->bd->flags,cur=0,stage=-1,i,mask=0,size;
  CFile *out;
  MemSet(&root,0,sizeof(CDirEntry));
  MemSet(&parent,0,sizeof(CDirEntry));
  MemSet(&data,0,sizeof(CCDVDUserData));
  MemSet(&prev,0,sizeof(CCDVDUserData));
  root.attr=parent.attr=RS_ATTR_DIR;
  root.user_data=&data;
  root.full_name="C:/";
  root.sub=files;
  parent.user_data=&prev;
  prev.loc=41;
  prev.short_dir_blks=3;
  prev.long_dir_blks=4;
  for (i=0;i<45;i++) {
    de=files+i;
    StrPrint(de->name,"Entry%06d",i);
    de->full_name="C:/NOFILE.X";
    if (i<44) de->next=de+1;
  }
  dv->bd->flags&=~BDF_READ_ONLY;
  DVDFileCreate2(NULL,&root,p,q,&cur,&parent,FALSE,NULL,NULL);
  if (cur==4 && data.short_dir_blks==2 && data.long_dir_blks==2) mask|=1;
  out=FOpen(dst,"w",16);
  cur=0;
  DVDFileCreate2(out,&root,p,q,&cur,&parent,TRUE,"C:/nofile.x",&stage);
  FClose(out);
  buf=FileRead(dst,&size);
  if (size==8192 && stage==-1 && cur==4) mask|=2;
  e=buf+34;
  if (e->loc.little==41 && e->size.little==6144) mask|=4;
  e=buf+4096+34;
  if (e->loc.little==44 && e->size.little==8192) mask|=8;
  if (buf[1960]==44 && !buf[2004] && !buf[2047]) mask|=16;
  e=buf+2048;
  if (e->len==44 && !StrCmp(&e->name,"Entry000044")) mask|=32;
  if (buf[6034]==55 && !buf[6089] && !buf[6143]) mask|=64;
  e=buf+6144;
  if (e->len==55 && e->name_len==22 && buf[6196]=='3' && buf[6198]=='5') mask|=128;
  Free(buf);
  for (i=0;i<45;i++) {
    de=files+i;
    Free(de->user_data);
  }
  Free(files);
  Del(dst,,,FALSE);
  dv->bd->flags=flags;
  "ISO boundary %X DONE\n",mask;
}
