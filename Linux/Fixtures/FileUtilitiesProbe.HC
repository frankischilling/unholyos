I64 FileUtilitiesTree()
{
  CDirEntry dir,child,last,*tree;
  U8 *buf,*empty,*copy;
  I64 size,n,bits=0;

  empty=DirTreeSerialize(NULL,&size);
  if (empty && size==1 && !*empty && !DirTreeUnserialize(empty) &&
      !FileCnt(NULL))
    bits|=1;
  Free(empty);
  MemSet(&dir,0,sizeof(CDirEntry));
  MemSet(&child,0,sizeof(CDirEntry));
  MemSet(&last,0,sizeof(CDirEntry));
  dir.attr=RS_ATTR_DIR;
  StrCpy(dir.name,"Folder");
  dir.sub=&child;
  dir.next=&last;
  child.parent=&dir;
  child.full_name="B:/Folder/A.TXT";
  child.user_data=123;
  child.user_data2=456;
  child.clus=17;
  child.size=93;
  child.datetime=0x12345678ABCDEF01;
  StrCpy(child.name,"A.TXT");
  last.attr=RS_ATTR_COMPRESSED;
  last.clus=72;
  last.size=111;
  StrCpy(last.name,"B.BIN.Z");
  buf=DirTreeSerialize(&dir,&size);
  if (FileCnt(&dir)==2 && size==197 &&
      buf[0]==1 && buf[65]==1 && buf[130]==0 && buf[131]==1 && buf[196]==0 &&
      !MemCmp(buf+1,&dir.start,CDIR_SIZE) &&
      !MemCmp(buf+66,&child.start,CDIR_SIZE) &&
      !MemCmp(buf+132,&last.start,CDIR_SIZE))
    bits|=2;
  tree=DirTreeUnserialize(buf);
  if (tree && tree->sub && tree->next && !tree->sub->parent &&
      !tree->sub->full_name && !tree->sub->user_data && !tree->sub->user_data2 &&
      tree->sub->clus==17 && tree->sub->size==93 &&
      tree->sub->datetime==child.datetime && FileCnt(tree)==2)
    bits|=4;
  copy=DirTreeSerialize(tree,&n);
  if (size==n && !MemCmp(buf,copy,n))
    bits|=8;
  Free(copy);
  DirTreeDel(tree);
  Free(buf);
  return bits;
}

U0 FileUtilitiesProbe()
{
  U8 *saved=DirCur,*data=MAlloc(1024),*out;
  I64 bits=FileUtilitiesTree,n,stored,found;
  CDirEntry *tree;

  MemSet(data,0x58,1024);
  if (DirMk("B:/FileUtil") && DirMk("B:/FileUtil/Sub") &&
      FileWrite("B:/FileUtil/A.TXT",data,777) &&
      FileWrite("B:/FileUtil/Sub/B.TXT",data,48) &&
      FileWrite("B:/FileUtil/C.BIN.Z",data,900) && Cd("B:/FileUtil")) {
    tree=FilesFind("*",FUF_RECURSE);
    if (FileCnt(tree)==3 && tree->attr&RS_ATTR_DIR &&
        Size("A.TXT")==777+tree->size && Size("A.TXT","-r")==777 &&
        Size("A.TXT","-r",512)==1024)
      bits|=16;
    DirTreeDel(tree);
    stored=Size("C.BIN.Z","-r");
    if (0<stored && stored<512 && Size("C.BIN.Z","-r+x")==900 &&
        Size("C.BIN.Z","-r+x",512)==512)
      bits|=32;
    found=FF("*.TXT*");
    if (found==2 && FF("*.TXT*","-r")==1)
      bits|=64;
    if (Zip==2 && !Zip && !FileFind("A.TXT") && FileFind("A.TXT.Z") &&
        FileFind("Sub/B.TXT.Z") && FileFind("C.BIN.Z"))
      bits|=128;
    if (Unzip==3 && !Unzip && !FileFind("C.BIN.Z") &&
        FileFind("Sub/B.TXT") && FileFind("C.BIN")) {
      out=FileRead("A.TXT",&n);
      if (out && n==777 && !MemCmp(out,data,n))
        bits|=256;
      Free(out);
    }
  }
  Cd(saved);
  Free(saved);
  Free(data);
  "File utilities %X\n",bits;
  "File utilities done\n";
}

FileUtilitiesProbe;
