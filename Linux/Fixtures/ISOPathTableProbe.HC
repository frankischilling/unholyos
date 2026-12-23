// Exercise Terry A. Davis's DskISO9660.HC helpers with caller-owned buffers.
I64 ISOPathOrder(Bool big)
{
  CDirEntry root,a,file,b,child;
  CCDVDUserData da,db,dc;
  U8 p[64],q[64];
  CISO1PathEntry *s=p,*t=q,*item;
  I64 m=10,n=10,first=0x4567,bits=0;
  I64 loc=0x10203456,wide=0x10203459,parent=0x1234,sub=0x4567;
  if (big) {
    loc=0x56342010;
    wide=0x59342010;
    parent=0x3412;
    sub=0x6745;
  }
  MemSet(&root,0,sizeof(CDirEntry));
  MemSet(&a,0,sizeof(CDirEntry));
  MemSet(&file,0,sizeof(CDirEntry));
  MemSet(&b,0,sizeof(CDirEntry));
  MemSet(&child,0,sizeof(CDirEntry));
  root.sub=&a;
  a.next=&file;
  file.next=&b;
  a.sub=&child;
  a.attr=b.attr=child.attr=RS_ATTR_DIR;
  StrCpy(a.name,"Odd");
  StrCpy(b.name,"AB");
  StrCpy(child.name,"Z");
  a.user_data=&da;
  b.user_data=&db;
  child.user_data=&dc;
  da.loc=0x10203456;
  db.loc=77;
  dc.loc=99;
  da.short_dir_blks=3;
  db.short_dir_blks=dc.short_dir_blks=1;
  da.path_entry_num=db.path_entry_num=dc.path_entry_num=-1;
  if (sizeof(CCDVDUserData)==32 && sizeof(CISO1PathEntry)==10 &&
      DVDTableLen(&root,&m,&n,7)==9 && m==42 && n==46) bits|=1;
  MemSet(p,0x55,64);
  MemSet(q,0x66,64);
  DVDFillPathTable(&root,&s,&t,0x1234,big,&first,1,1);
  if (first==0x4569 && da.path_entry_num==0x4567 && db.path_entry_num==0x4568 &&
      dc.path_entry_num==-1 && s==p+22 && t==q+26) bits|=2;
  item=p;
  if (item->name_len==3 && item->ext_attr_len==0x55 &&
      item->blk==loc && item->parent_entry_num==parent &&
      !MemCmp(&item->name,"Odd",4)) bits|=4;
  item=q;
  if (item->name_len==6 && item->ext_attr_len==0x66 &&
      item->blk==wide && item->parent_entry_num==parent &&
      q[8]==0x66 && q[9]=='O' && q[10]==0x66 && q[11]=='d' &&
      q[12]==0x66 && q[13]=='d') bits|=8;
  if (p[12]==2 && p[20]=='A' && p[21]=='B' && !p[22] && p[23]==0x55 &&
      q[14]==4 && q[23]=='A' && q[25]=='B' && q[26]==0x66) bits|=16;
  DVDFillPathTable(&root,&s,&t,0x1234,big,&first,1,2);
  if (first==0x456A && dc.path_entry_num==0x4569 && s==p+32 && t==q+36)
    bits|=32;
  item=p+22;
  if (item->parent_entry_num==sub &&
      item->name_len==1 && item->name=='Z' && !p[31]) bits|=64;
  item=q+26;
  if (item->parent_entry_num==sub &&
      item->name_len==2 && q[35]=='Z' && q[36]==0x66) bits|=128;
  return bits;
}

"ISO tables %X DONE\n",ISOPathOrder(FALSE)+ISOPathOrder(TRUE)<<8;
