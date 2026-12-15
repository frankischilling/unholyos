U8 *NeoFetchCPUName(U8 *name)
{
  CRAXRBCRCXRDX r;
  I64 i,j;

  CPUId(0x80000000,&r);
  if (r.rax(U32)>=0x80000004) {
    for (i=0;i<3;i++) {
      CPUId(0x80000002+i,&r);
      j=i*16;
      MemCpy(name+j,&r.rax,4);
      MemCpy(name+j+4,&r.rbx,4);
      MemCpy(name+j+8,&r.rcx,4);
      MemCpy(name+j+12,&r.rdx,4);
    }
    name[48]=0;
  } else {
    CPUId(0,&r);
    MemCpy(name,&r.rbx,4);
    MemCpy(name+4,&r.rdx,4);
    MemCpy(name+8,&r.rcx,4);
    name[12]=0;
  }
  while (*name==' ')
    name++;
  return name;
}

U0 NeoFetch()
{//Show a system summary in the current terminal.
  U8 brand[49],*name,*os="TempleOS";
  I64 seconds=ToI64(tS),used=sys_code_bp->used_u8s,
      total=sys_code_bp->alloced_u8s;

  if (HashFind("__unholyos_compiler.CInitStatus",Fs->hash_table,
        HTT_EXPORT_SYS_SYM))
    os="UnholyOS";
  name=NeoFetchCPUName(brand);
  if (sys_data_bp && sys_data_bp!=sys_code_bp) {
    used+=sys_data_bp->used_u8s;
    total+=sys_data_bp->alloced_u8s;
  }

  "\n";
  "$$BROWN$$      /\\      $$FG$$$$BLUE$$OS       $$FG$$%s x86-64\n",os;
  "$$BROWN$$     /__\\     $$FG$$$$BLUE$$Version  $$FG$$%5.3f\n",sys_os_version;
  "$$BROWN$$    /____\\    $$FG$$$$BLUE$$CPU      $$FG$$%s\n",name;
  "$$BROWN$$    | || |    $$FG$$$$BLUE$$Cores    $$FG$$%d\n",mp_cnt;
  "$$BROWN$$    | || |    $$FG$$$$BLUE$$Uptime   $$FG$$%dd %dh %dm %ds\n",
        seconds/86400,seconds/3600%24,seconds/60%60,seconds%60;
  "$$BROWN$$   _|_||_|_   $$FG$$$$BLUE$$Heap     $$FG$$%d / %d MiB\n",
        used/0x100000,total/0x100000;
  "$$BROWN$$  |________|  $$FG$$$$BLUE$$Terminal $$FG$$%d x %d cells\n",
        text.cols,text.rows;
  "              $$BLUE$$Boot     $$FG$$%C:/\n",blkdev.boot_drv_let;
}

NeoFetch;
