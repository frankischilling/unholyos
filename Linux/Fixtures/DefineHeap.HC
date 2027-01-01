// Kernel/KDefine.HC allocates the record, name, data and link on
// the current task's heap. CMemUsed.start depends on _CFG_HEAP_DBG.
Bool DefineHeapOwner(U8 *p,I64 bytes)
{
  CMemUsed *mem=p-sizeof(CMemUsed);
  return p && mem->hc==Fs->data_heap && MHeapCtrl(p)==Fs->data_heap &&
         MSize(p)>=bytes && MSize2(p)==sizeof(CMemUsed)+MSize(p);
}

I64 DefineHeapTest()
{
  I64 bits=0,used=Fs->data_heap->used_u8s;
  U8 name[32],text[32];
  CHashDefineStr *entry;
  MemSet(name,0x5A,sizeof(name));
  MemSet(text,0x5A,sizeof(text));
  StrCpy(name,"ST_FRAME_DEFINE");
  StrCpy(text,"Alpha");
  entry=DefineLoad(name,text);
  if (DefineHeapOwner(entry,sizeof(CHashDefineStr))) bits|=1;
  if (DefineHeapOwner(entry->str,16) && entry->str!=name) bits|=2;
  if (DefineHeapOwner(entry->data,6) && entry->data!=text) bits|=4;
  if (entry->src_link && DefineHeapOwner(entry->src_link,StrLen(entry->src_link)+1))
    bits|=8;
  if (name[31]==0x5A && text[31]==0x5A && !StrCmp(entry->data,"Alpha"))
    bits|=16;
  if (HashRemDel(entry,Fs->hash_table) && Fs->data_heap->used_u8s==used)
    bits|=32;

  StrCpy(text,"7/8");
  if (Str2ColorU32(text)==0x40080007 && !StrCmp(text,"8")) bits|=64;
  if (Fs->data_heap->used_u8s-used==sizeof(CMemUsed)+8) bits|=128;
  return bits;
}

"Define heap %X DONE\n",DefineHeapTest;
