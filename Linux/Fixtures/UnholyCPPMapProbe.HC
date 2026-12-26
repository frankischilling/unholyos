U8 *native_map_cpc;

Bool NativeMapFile(U8 *pc,U8 *path)
{
  U8 *name=SrcFileName(pc,64);
  Bool found=name && !StrCmp(name+2,path) && FileFind(name,,FUF_Z_OR_NOT_Z);
  Free(name);
  return found;
}

Bool NativeMapInterior(CHashExport *sym)
{
  CDbgInfo *dbg=sym->dbg_info;
  if (!dbg)
    return FALSE;
  U32 *tail=dbg->body+dbg->max_line-dbg->min_line+2;
  if (tail[0]!=0x3152534E)
    return FALSE;
  U32 *row=tail+3;
  I64 i,end;
  for (i=0;i<tail[2];i++,row+=3) {
    end=tail[-1]-sym->val;
    if (i+1<tail[2])
      end=row[3];
    if (row[1] && end>row[0]+1) {
      U8 *point=sym->val+row[0]+1;
      return SrcLineNum(point,1)==row[1] &&
          NativeMapFile(point,"/Compiler/CMain.UCPP");
    }
  }
  return FALSE;
}

Bool NativeMapLabel(U8 *name)
{
  CHashExport *sym=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  U8 *link=MStrPrint("MN:%s",name),*label=MStrPrint("%s:",name);
  U8 *file=NULL,*body,*instruction;
  I64 line=0,pc_line;
  Bool ok=FALSE;
  if (sym && EdLinkCvt(link,&file,,&line,EDF_BAIL)==LK_FILE_LINE &&
      file && !StrCmp(file+2,"/Kernel/StrA.asm") && line>0) {
    pc_line=SrcLineNum(sym->val,1);
    body=DocLineRead(file,line);
    instruction=DocLineRead(file,pc_line);
    ok=body && StrMatch(label,body) && instruction && StrMatch("PUSH",instruction) &&
       StrMatch("RAX",instruction) && pc_line!=line;
    Free(body);
    Free(instruction);
  }
  Free(file);
  Free(label);
  Free(link);
  return ok;
}

U0 NativeMapProbe()
{
  CHashTable *table=Fs->hash_table;
  U8 *start=HashVal(HashFind("SYS_KERNEL",table,HTT_EXPORT_SYS_SYM));
  U8 *kpc=HashVal(HashFind("__unholyos_sysv.MSize",table,HTT_EXPORT_SYS_SYM));
  CHashExport *compiler=HashFind("__unholyos_sysv.ExePutS",table,HTT_EXPORT_SYS_SYM);
  I64 checks=0;
  native_map_cpc=HashVal(compiler);
  if (FileFind("::/Kernel/Kernel.MAP.Z") && FileFind("::/Compiler/Compiler.MAP.Z") &&
      FileFind("::/Kernel/KernelA.UHPP"))
    checks|=1;
  if (NativeMapFile(kpc,"/Kernel/Mem/MAllocFree.UCPP") && SrcLineNum(kpc,64)>0)
    checks|=2;
  if (NativeMapFile(native_map_cpc,"/Compiler/CMain.UCPP") &&
      SrcLineNum(native_map_cpc,64)>0 && NativeMapInterior(compiler))
    checks|=4;
  if (NativeMapFile(&Cmp,"/Compiler/CMain.asm") &&
      NativeMapFile(start,"/Kernel/KStart16.asm") && SrcLineNum(start)>0 &&
      NativeMapFile(&BIOSTotalMem,"/Kernel/Mem/MemPhysical.asm"))
    checks|=8;
  "Assembly labels %d\n",NativeMapLabel("PUT_STR")+NativeMapLabel("PUT_CHARS");
  "Native boot maps %X\n",checks;
}

U0 NativeMapOpen()
{
  "Native source editor %d\n",Ed("AD:native_map_cpc,64");
}
