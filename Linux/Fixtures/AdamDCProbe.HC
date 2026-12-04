#ifjit
asm {
_ADAM_MEMSET_U32_ABI::
  PUSH RBP
  MOV RBP,RSP
  PUSH RDI
  PUSHFD
  CLI
  MOV RDI,1234
  PUSH U64 SF_ARG3[RBP]
  PUSH U64 SF_ARG2[RBP]
  PUSH U64 SF_ARG1[RBP]
  XOR EAX,EAX
  STC
  STD
  CALL _MEMSET_U32
  PUSHFD
  POP RDX
  AND RDX,0xCC5
  CMP RDX,0x45
  JNE @@fail
  CMP RDI,1234
  JNE @@fail
  TEST RCX,RCX
  JNZ @@fail
  MOV RDX,U64 SF_ARG1[RBP]
  MOV RCX,U64 SF_ARG3[RBP]
  LEA RDX,[RDX+RCX*4]
  CMP RAX,RDX
  JNE @@fail
  MOV EAX,1
  JMP @@done
@@fail:
  XOR EAX,EAX
@@done:
  POPFD
  POP RDI
  POP RBP
  RET1 24
}
_extern _ADAM_MEMSET_U32_ABI Bool AdamMemSetU32ABI(U32 *dst,I64 value,I64 cnt);

Bool AdamDCSource()
{
  U8 *name="DCNew\0DCRst\0DCDepthBufRst\0DCAlias\0DCCopy\0DCLighting\0"
           "DCSave\0DCLoad\0GRRead\0GRWrite\0DCScrnCapture\0";
  CHashFun *fun;
  for (;*name;name+=StrLen(name)+1) {
    fun=HashFind(name,Fs->hash_table,HTT_FUN);
    if (!fun || !fun->src_link || !StrMatch("/Adam/Gr/GrDC.HC",fun->src_link))
      return FALSE;
  }
  return TRUE;
}

Bool AdamDCFill()
{
  U32 a[67];
  I64 cnt,i;
  for (cnt=0;cnt<=65;cnt++) {
    MemSet(a,0,sizeof(a));
    if (!AdamMemSetU32ABI(a+1,0x123456789ABCDEF0,cnt) || a[0] || a[cnt+1])
      return FALSE;
    for (i=1;i<=cnt;i++)
      if (a[i]!=0x9ABCDEF0) return FALSE;
  }
  return TRUE;
}

Bool AdamDCFiles()
{
  return FileFind("::/Doc/GRFiles.DD.Z") && FileFind("::/Doc/Transform.DD.Z") &&
      GR_SCALE==1<<32 && GR_FILE_MAX==
      offset(CDC.end)-offset(CDC.start)+COLORS_NUM*sizeof(CBGR48)+
          sizeof(CArcCtrl)+GR_WIDTH*GR_HEIGHT;
}

U0 AdamDCProbe()
{
  CDC *dc=DCNew(13,3),*alias,*copy,*loaded;
  I32 *depth;
  I64 checks=0,x=4,y=-2,z=9,size,used;
  U8 *data;
  if (AdamDCSource) checks|=1;
  // DCDel releases a shared depth pointer even for an alias.
  DCFill(dc,RED);
  alias=DCAlias(dc);
  alias->body[17]=BLUE;
  DCDel(alias);
  depth=DCDepthBufAlloc(dc);
  if (dc->width==13 && dc->width_internal==16 && dc->height==3 &&
      dc->transform==&DCTransform && dc->lighting==&DCLighting &&
      depth[0]==I32_MAX && depth[47]==I32_MAX) {
    dc->x=3;
    dc->transform(dc,&x,&y,&z);
    if (x==7 && y==-2 && z==9) checks|=2;
  }
  depth[47]=123;
  copy=DCCopy(dc,Fs);
  if (dc->body[17]==BLUE && copy->body!=dc->body && copy->body[17]==BLUE &&
      copy->depth_buf!=depth && copy->depth_buf[47]==123)
    checks|=4;
  DCDel(copy);

  dc->palette[BLUE]=0x123456789ABC;
  data=DCSave(dc,&size);
  loaded=DCLoad(data,&used);
  if (size==used && loaded->flags&DCF_PALETTE && loaded->width_internal==16 &&
      loaded->palette[BLUE]==0x123456789ABC && !MemCmp(loaded->body,dc->body,48))
    checks|=8;
  DCDel(loaded);
  Free(data);
  DCDel(dc);
  if (AdamDCFill) checks|=16;
  if (AdamDCFiles) checks|=32;
  "Adam device context %X DONE\n",checks;
}

AdamDCProbe;
#else
public I64 AdamDCModuleValue()
{
  CDC *dc=DCNew(13,3);
  I64 res=0;
  if (dc && dc->width_internal==16 && dc->transform==&DCTransform)
    res=GR_FILE_MAX;
  DCDel(dc);
  return res;
}
#endif
