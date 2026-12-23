// Exercise Terry A. Davis's Ui and Kernel/FunSeg.HC with editable line tables.
U0 UAsmSourceProbe()
{
  CHashTable table,*old=Fs->hash_table;
  CHashFun fun,other;
  CHash *head=&fun;
  CDbgInfo *map=CAlloc(48);
  CFunSegCache *cache=dbg.fun_seg_cache,*entry,saved;
  U8 *pc=CAlloc(32,Fs->code_heap),*rip,buf[1024],*src,*base=NULL,
     *expected="FL:B:/Ui.HC,41";
  I64 i,j,k,bits=0,offset;
  Bool raw,single;

  MemSet(&table,0,sizeof(CHashTable));
  MemSet(&fun,0,sizeof(CHashFun));
  MemSet(&other,0,sizeof(CHashFun));
  table.body=&head;
  table.next=old;
  fun.type=other.type=HTT_FUN;
  fun.str="UiFirst";
  other.str="UiSecond";
  fun.exe_addr=pc;
  other.exe_addr=pc+6;
  pc[0]=0x48;
  pc[1]=0xB8;
  fun.src_link="FL:B:/Ui.HC,40";
  fun.dbg_info=map;
  map->min_line=40;
  map->max_line=45;
  map->body[1]=pc;
  map->body[3]=pc+4;
  map->body[4]=pc+12;
  map->body[6]=pc+32;

  single=SingleUser(TRUE);
  raw=Raw(FALSE);
  Fs->hash_table=&table;
  for (i=0;i<2;i++) {
    if (i) {
      map->body[0]=pc+2;
      base=pc;
      expected="FL:B:/Ui.HC,40";
    }
    rip=pc;
    k=dbg.fun_seg_cache_index;
    Ui(buf,&rip);
    if (dbg.fun_seg_cache_index==k+3) {
      for (j=0;j<3;j++) {
        if (i && j==2)
          base=pc+2;
        if (cache[(k+j)&255].base!=base ||
            cache[(k+j)&255].limit!=pc+32 ||
            StrCmp(cache[(k+j)&255].str,"UiFirst"))
          break;
      }
      if (j==3)
        bits|=1<<i;
    }
    src=SrcEdLink(pc,1);
    if (src && !StrCmp(src,expected) &&
        StrMatch(src,buf) && StrMatch("&UiFirst+0x0000",buf))
      bits|=4<<i;
    Free(src);
    if (rip==pc+10 && StrMatch("&UiFirst+0x0006",buf) &&
        FunSegFind(pc+6,&offset)==&fun && offset==6)
      bits|=16<<i;
  }
  fun.next=&other;
  rip=pc;
  Ui(buf,&rip);
  if (StrMatch("&UiFirst+0x0000",buf) && StrMatch("&UiSecond+0x0000",buf))
    bits|=64;
  other.exe_addr=pc+5;
  rip=pc;
  Ui(buf,&rip);
  if (StrMatch("&UiSecond+0x0001",buf))
    bits|=128;
  // A future timestamp wins for just the addresses in this slot.
  k=dbg.fun_seg_cache_index;
  entry=&cache[(k+8)&255];
  MemCpy(&saved,entry,sizeof(CFunSegCache));
  entry->base=pc+6;
  entry->limit=pc+10;
  StrCpy(entry->str,"UiCached");
  entry->time_stamp=tS+60.0;
  rip=pc;
  Ui(buf,&rip);
  if (dbg.fun_seg_cache_index==k+2 && StrMatch("&UiFirst+0x0000",buf) &&
      StrMatch("&UiCached+0x0000",buf))
    bits|=256;
  entry->base=pc;
  entry->limit=pc+6;
  rip=pc;
  Ui(buf,&rip);
  if (dbg.fun_seg_cache_index==k+2 && StrMatch("&UiCached+0x0000",buf) &&
      StrMatch(expected,buf) && StrMatch("&UiSecond+0x0001",buf))
    bits|=512;
  MemCpy(entry,&saved,sizeof(CFunSegCache));
  Fs->hash_table=old;
  Raw(raw);
  SingleUser(single);
  Free(map);
  Free(pc);
  "Ui source %X DONE\n",bits;
}
UAsmSourceProbe;
