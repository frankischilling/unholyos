I64 BufferCodecProbe()
{
  U8 src[512],*out;
  CArcCompress *arc;
  I64 i,bits=0;

  if (sizeof(CArcCompress)==17 &&
      offset(CArcCompress.compression_type)==16 &&
      offset(CArcCompress.body)==17)
    bits|=1;
  src[0]=0xE1;
  arc=CompressBuf(src,1);
  if (arc && arc->compression_type==CT_NONE && arc->compressed_size==18 &&
      arc->expanded_size==1 && (&arc->body)(U8 *)[0]==0xE1) {
    out=ExpandBuf(arc);
    if (out && out[0]==0xE1 && !out[1])
      bits|=2;
    Free(out);
  }
  Free(arc);
  arc=CompressBuf("A",1);
  if (arc && arc->compression_type==CT_7_BIT && arc->compressed_size==18) {
    out=ExpandBuf(arc);
    if (out && out[0]=='A' && !out[1])
      bits|=256;
    Free(out);
  }
  Free(arc);
  for (i=0;i<512;i++)
    src[i]='B';
  arc=CompressBuf(src,512,Fs->code_heap);
  if (arc && arc->compression_type==CT_7_BIT && arc->compressed_size<512 &&
      arc->expanded_size==512 && MHeapCtrl(arc)==Fs->code_heap) {
    out=ExpandBuf(arc,Fs->code_heap);
    if (out && MHeapCtrl(out)==Fs->code_heap && !MemCmp(out,src,512) &&
        !out[512])
      bits|=4;
    Free(out);
  }
  Free(arc);
  arc=CompressBuf("",0);
  if (arc && arc->compression_type==CT_NONE && arc->compressed_size==17 &&
      !arc->expanded_size) {
    out=ExpandBuf(arc);
    if (out && !*out)
      bits|=512;
    Free(out);
  }
  Free(arc);
  for (i=0;i<512;i++)
    src[i]=0xE1;
  arc=CompressBuf(src,512);
  if (arc && arc->compression_type==CT_8_BIT && arc->compressed_size<512) {
    out=ExpandBuf(arc);
    if (out && !MemCmp(out,src,512) && !out[512])
      bits|=8;
    Free(out);
  }
  Free(arc);
  return bits;
}

U0 FileReportsProbe()
{
  U8 *a="abc\ndef\n",*b="xyz\n",*text,*bytes;
  CDirEntry *tree,*restored;
  CDoc *doc;
  I64 bits=BufferCodecProbe,lines=0,root=0,nested=0,stored=0;

  if (DirMk("B:/FileRep") && DirMk("B:/FileRep/Sub") &&
      FileWrite("B:/FileRep/A.HC",a,StrLen(a)) &&
      FileWrite("B:/FileRep/Sub/B.HC.Z",b,StrLen(b))) {
    tree=FilesFind("B:/FileRep/*.HC*",FUF_RECURSE);
    lines=LineRep1(tree);
    if (tree && tree->sub && tree->next) {
      root=tree->next->user_data;
      nested=tree->sub->user_data;
      if (lines==root+nested && root==3 && nested==2 &&
          tree->user_data==nested)
        bits|=16;
      doc=DocNew;
      LineRep2(doc,tree);
      text=DocSave(doc);
      if (text && StrFind("Sub",text) &&
          StrFind("FI:B:/FileRep/A.HC",text) &&
          StrFind("FI:B:/FileRep/Sub/B.HC.Z",text))
        bits|=32;
      Free(text);
      DocDel(doc);

      bytes=DirTreeSerialize(tree);
      restored=DirTreeUnserialize(bytes);
      doc=DocNew;
      LineRep2(doc,restored);
      text=DocSave(doc);
      if (text && StrFind("A.HC",text) && StrFind("B.HC.Z",text) &&
          !StrFind("B:/FileRep",text))
        bits|=64;
      Free(text);
      DocDel(doc);
      DirTreeDel(restored);
      Free(bytes);
    }
    DirTreeDel(tree);
    stored=Size("B:/FileRep/Sub/B.HC.Z","-r");
    if (LineRep("B:/FileRep/*.HC*")==lines &&
        SizeRep("B:/FileRep/*.HC*")==StrLen(a)+stored &&
        SizeRep("B:/FileRep/*.HC*","+x")==12)
      bits|=128;
  }
  "File reports %X %d %d %d\n",bits,lines,root,nested;
  "File reports done\n";
}

FileReportsProbe;
