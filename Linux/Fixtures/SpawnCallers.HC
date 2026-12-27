// Check Kernel/KExcept.HC's caller order before and after MakeHome's maps.
U8 *spawn_job_pc,*spawn_que_pc,*spawn_pc;

Bool SpawnFrame(U8 *pc,U8 *name,U8 *source,Bool mapped)
{
  I64 offset,line;
  CHash *sym=FunSegFind(pc,&offset);
  U8 *s,*expect,*file,*link;
  Bool okay;
  if (!sym || StrCmp(sym->str,name) || offset<=0)
    return FALSE;
  s=MStrPrint("%p",pc);
  expect=MStrPrint("&%s+0x%04X",name,offset);
  okay=!StrCmp(s,expect);
  Free(expect);
  Free(s);
  if (okay && mapped) {
    file=SrcFileName(pc,64);
    line=SrcLineNum(pc,64);
    link=SrcEdLink(pc,64);
    expect=MStrPrint("FL:%s,%d",file,line);
    okay=file && StrMatch(source,file)==file+2 && FileFind(file,,FUF_Z_OR_NOT_Z) && line>0 &&
          link && !StrCmp(link,expect);
    Free(expect);
    Free(link);
    Free(file);
  }
  return okay;
}

U0 SpawnCallerEntry(U8 *) {}

Bool SpawnCaller(I64 depth,Bool mapped)
{
  U8 **p=Fs->except_callers;
  I64 offset;
  CHash *caller;
  Bool okay=FALSE;
  try {
    if (!depth)
      JobQue(&SpawnCallerEntry,,mp_cnt);
    else if (depth==1)
      SpawnQue(&SpawnCallerEntry,,,mp_cnt);
    else
      Spawn(&SpawnCallerEntry,,,mp_cnt);
  } catch {
    Fs->catch_except=TRUE;
    if (depth==2) {
      spawn_job_pc=p[0];
      spawn_que_pc=p[1];
      spawn_pc=p[2];
    }
    caller=FunSegFind(p[depth+1],&offset);
    okay=Fs->except_ch=='MultCore' && caller && !StrCmp(caller->str,"SpawnCaller") &&
      offset>0 && p[depth+1]-offset==&SpawnCaller &&
      SpawnFrame(p[0],"JobQue","/Kernel/MultiProc.",mapped) &&
      (depth<1 || SpawnFrame(p[1],"SpawnQue","/Kernel/MultiProc.",mapped)) &&
      (depth<2 || SpawnFrame(p[2],"Spawn","/Kernel/KTask.",mapped));
    if (!okay)
      "Caller %d %p %p %p %p\n",depth,p[0],p[1],p[2],p[3];
  }
  return okay;
}

U0 SpawnCallers()
{
  Bool mapped=FileFind("::/Kernel/Kernel.MAP.Z");
  I64 i,bits=0;
  for (i=0;i<3;i++)
    if (SpawnCaller(i,mapped)) Bts(&bits,i);
  "Spawn callers %X %d DONE\n",bits,mapped;
}

SpawnCallers;
