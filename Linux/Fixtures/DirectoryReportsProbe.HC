// Exercise Terry A. Davis's ADskB.HC and LineRep.HC interfaces.
I64 dr_check[27],dr_entry[8];
U8 dr_text[4096],dr_bytes[128*65+1];

U0 DRSiblings()
{
  CDirEntry *nodes=CAlloc(128*sizeof(CDirEntry)),*p,*copy=NULL,*a[128];
  I64 i,n=0,count=0;
  for (i=0;i<128;i++) {
    p=&nodes[i];
    if (i<127) p->next=&nodes[i+1];
    p->user_data=i+1;
    p->name[0]='A'+i%26;
    p->clus=0x100000000+i;
    p->size=511*i;
    p->datetime=0x123456789ABC0000+i;
  }
  dr_check[24]=DirTreeSerializeSize(nodes)==sizeof(dr_bytes) &&
               DirTreeSerializeFill(nodes,dr_bytes)==sizeof(dr_bytes);
  dr_check[25]=DirTreeUnserialize2(dr_bytes,&copy)==dr_bytes+sizeof(dr_bytes);
  FOFlatten(copy,a,&n);
  for (i=0;i<n;i++) {
    p=a[i];
    if (!p->user_data && !MemCmp(&p->start,&nodes[i].start,CDIR_SIZE) &&
        (i==127 && !p->next || i<127 && p->next==a[i+1])) count++;
    DirEntryDel(p);
  }
  dr_check[26]=count;
  Free(nodes);
}

U0 DRTree(CDirEntry *tree)
{
  CDirEntry *copy=NULL,*empty=tree,*a[5],*c=tree->sub->sub;
  U8 *buf,*end,*bytes;
  I64 i=1,n,size=DirTreeSerializeSize(tree);

  dr_check[4]=FileCnt(tree);
  dr_check[5]=size;
  buf=MAlloc(size+2);
  MemSet(buf,0xAE,size+2);
  dr_check[6]=DirTreeSerializeFill(tree,buf+1);
  bytes=DirTreeSerialize(tree,&n);
  dr_check[7]=size==n && !MemCmp(buf+1,bytes,n) &&
              buf[0]==0xAE && buf[size+1]==0xAE;
  dr_check[8]=size==328 && buf[1]==1 && buf[66]==1 && buf[131]==1 &&
              !buf[196] && buf[197]==1 && !buf[262] && buf[263]==1 &&
              !buf[328] && !MemCmp(buf+132,&c->start,CDIR_SIZE);
  end=DirTreeUnserialize2(buf+1,&copy);
  dr_check[9]=end==buf+size+1 && *end==0xAE && FileCnt(copy)==3;
  dr_check[10]=DirTreeUnserialize2(end-1,&empty)==end && !empty;
  c=copy->sub->sub;
  dr_check[11]=!c->next && !c->full_name && !c->parent && !c->user_data &&
               !c->user_data2 && !MemCmp(&c->start,buf+132,CDIR_SIZE);
  a[0]=a[4]=tree;
  FOFlatten(copy,a,&i);
  dr_check[12]=i==4 && a[0]==tree && a[4]==tree && a[1]==c &&
               !StrCmp(a[1]->name,"C.HC.Z") && !StrCmp(a[2]->name,"B.HC") &&
               !StrCmp(a[3]->name,"A.HC");
  while (--i) DirEntryDel(a[i]);
  Free(bytes);
  Free(buf);
}

U0 DRSizes(CDirEntry *tree)
{
  CDirEntry *sub=tree->sub,*c=sub->sub;
  I64 flags=FUF_RECURSE,dirs=tree->size+sub->size,n;
  I64 stored=c->size+12;
  CDoc *doc=DocNew,*old=Fs->put_doc;
  U8 *s;

  dr_check[13]=Size1(tree,&flags,0)==stored+dirs &&
               tree->user_data==stored+dirs-8 && c->user_data==c->size;
  dr_check[14]=SizeRep1(tree,&flags)==stored && sub->user_data==c->size &&
               tree->user_data==stored-8 && tree->next->user_data==8;
  flags|=FUF_EXPAND;
  dr_check[15]=Size1(tree,&flags,0)==1036+dirs && sub->user_data==1024+sub->size;
  dr_check[16]=SizeRep1(tree,&flags);
  dr_check[17]=tree->user_data==1028 && sub->user_data==1024 &&
               c->user_data==1024 && flags==(FUF_EXPAND|FUF_RECURSE);
  doc->flags|=DOCF_NO_CURSOR;
  SizeRep2(doc,tree);
  Fs->put_doc=doc;
  dr_check[18]=SizeRep("B:/DR/*.HC*","+x")==1036;
  Fs->put_doc=old;
  s=DocSave(doc,&n);
  MemSet(dr_text,0,sizeof(dr_text));
  if (n<sizeof(dr_text)) MemCpy(dr_text,s,n);
  Free(s);
  DocDel(doc);

  n=CeilU64(tree->size,512)+CeilU64(sub->size,512)+3*512;
  dr_check[19]=Size1(tree,&flags,512)==n && c->user_data==512 &&
               Size("B:/DR/*.HC*","+x",512)==n;
  dr_check[20]=Size("B:/DR/*.HC*","+x")==1036+dirs &&
               Size("B:/DR/*.HC*","-r+x")==8;
  dr_check[21]=LineRep1(tree)==134 && c->user_data==129 &&
               tree->user_data==131 && tree->next->user_data==3;
}

U0 DRRun()
{
  I64 i=0;
  CDirEntry *tree,*a[3];
  U8 data[1024],empty[2];

  dr_entry[0]=&DirTreeSerializeSize; dr_entry[1]=&DirTreeSerializeFill;
  dr_entry[2]=&DirTreeUnserialize2;  dr_entry[3]=&FOFlatten;
  dr_entry[4]=&Size1; dr_entry[5]=&SizeRep1; dr_entry[6]=&SizeRep2;
  empty[0]=empty[1]=0xDA;
  dr_check[0]=DirTreeSerializeSize(NULL)==1 && DirTreeSerializeFill(NULL,empty)==1 &&
              !empty[0] && empty[1]==0xDA;
  FOFlatten(NULL,a,&i);
  dr_check[1]=!i && !Size1(NULL,NULL,512) && !SizeRep1(NULL,NULL);
  dr_check[2]=DirMk("B:/DR") && DirMk("B:/DR/Sub") && DirMk("B:/DR/Sub/Deep");
  for (i=0;i<1024;i+=8) MemCpy(data+i,"abcdefg\n",8);
  dr_check[3]=FileWrite("B:/DR/A.HC","abc\ndef\n",8) &&
              FileWrite("B:/DR/Sub/B.HC","xyz\n",4) &&
              FileWrite("B:/DR/Sub/Deep/C.HC.Z",data,1024);
  tree=FilesFind("B:/DR/*.HC*",FUF_RECURSE);
  if (tree && tree->next && tree->sub && tree->sub->next && tree->sub->sub) {
    DRSizes(tree);
    DRTree(tree);
    i=0;
    FOFlatten(tree,a,&i);
    dr_check[22]=i==3 && !StrCmp(a[0]->full_name,"B:/DR/Sub/Deep/C.HC.Z") &&
                 !StrCmp(a[1]->full_name,"B:/DR/Sub/B.HC") &&
                 !StrCmp(a[2]->full_name,"B:/DR/A.HC");
    dr_check[23]=a[0]->user_data==129 && a[1]->user_data==2 && a[2]->user_data==3;
    while (i) DirEntryDel(a[--i]);
  }
  DRSiblings;
  dr_entry[7]=dr_bytes;
  "DRRESULT %X %X %X\n",dr_check,dr_entry,dr_text;
}
