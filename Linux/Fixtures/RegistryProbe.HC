#include "::/Demo/RegistryDemo.HC"

U0 RegistryReload()
{
  CDoc *saved=sys_registry_doc,*loaded;
  Bool (*cache)(),silent;
  U0 (*init)();
  CHash *entry;
  I64 bits=0,flags=sys_msg_flags[0];
  F64 version=registry_version;
  cache=&RegCache;
  init=&RegInit;
  if (saved && (*cache)() && sys_registry_doc==saved) bits|=1;
  if (!StrCmp(REGISTRY_FILENAME,"~/Registry.HC.Z")) bits|=2;
  entry=HashFind("RegCache",Fs->hash_table,HTT_FUN);
  if (entry && !(entry->type&HTF_PUBLIC)) bits|=4;
  entry=HashFind("RegInit",Fs->hash_table,HTT_FUN);
  if (entry && !(entry->type&HTF_PUBLIC)) bits|=8;
  sys_registry_doc=NULL;
  silent=Silent(ON);
  if (!(*cache)() && Silent(OFF)) bits|=16;
  loaded=sys_registry_doc;
  if (loaded && (*cache)() && sys_registry_doc==loaded && !Silent(OFF)) bits|=32;
  if (loaded && MHeapCtrl(loaded)==Fs->data_heap) bits|=64;
  sys_registry_doc=DocNew("T:/Scratch.HC.Z");
  RegWrite("Adam/SysMsgFlags","sys_msg_flags[0]++;\n");
  RegWrite("Adam/SysRegVer","registry_version=2.0;\n");
  sys_msg_flags[0]=12;
  (*init)();
  if (sys_msg_flags[0]==14 && registry_version==sys_os_version) bits|=128;
  (*init)();
  if (sys_msg_flags[0]==15 && registry_version==sys_os_version) bits|=256;
  RegWrite("Adam/Throw","throw('RegTest');\n");
  try {
    (*init)();
  } catch {
    if (Fs->except_ch=='RegTest') bits|=512;
    Fs->catch_except=TRUE;
  }
  sys_msg_flags[0]=flags;
  registry_version=version;
  DocDel(sys_registry_doc);
  sys_registry_doc=saved;
  DocDel(loaded);
  Silent(silent);
  "Registry reload %X DONE\n",bits;
}
RegistryReload;

public U0 RegistryProbe()
{
  I64 res=0,old_flags=sys_msg_flags[0];
  CBlkDev *bd;
  CDoc *registry=sys_registry_doc,*drive_doc;
  if (registry && registry_version==sys_os_version &&
      RegCnt("Adam/SysRegVer")>2) res|=1;
  if (!RegDft("RegistryProbe/Empty","") &&
      RegDft("RegistryProbe/Empty","98;\n") &&
      RegCnt("RegistryProbe/Empty")==2 &&
      !RegCnt("RegistryProbe/Unknown")) res|=2;
  if (!RegWrite("RegistryProbe/Value","%d+%d;\n",10,3) &&
      RegExe("RegistryProbe/Value")==13 &&
      RegAppend("RegistryProbe/Value","%d*%d;\n",7,9) &&
      RegExe("RegistryProbe/Value")==63 &&
      RegWrite("RegistryProbe/Value","%d;\n",17) &&
      RegExe("RegistryProbe/Value")==17) res|=4;
  if (Adam("%d+%d;",12,13)==25 &&
      !RegDft("RegistryProbe/Adam",
        "if (Fs==adam_task) sys_msg_flags[0]=71;\n",TRUE) &&
      sys_msg_flags[0]==71 &&
      RegDft("RegistryProbe/Adam","sys_msg_flags[0]=99;\n",TRUE) &&
      sys_msg_flags[0]==71) res|=8;
  sys_msg_flags[0]=old_flags;
  if (RegExe("DemoCompany/Game1/SimpleVal")==1235) res|=16;
  if (registry && !DrvIsWritable(*registry->filename.name)) res|=32;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (DrvIsWritable('B')) {
    Del("B:/RegistryProbe.HC.Z",,,FALSE);
    drive_doc=DocNew("B:/RegistryProbe.HC.Z");
    sys_registry_doc=drive_doc;
    if (!RegDft("Disk/Value","11;\n") &&
        DocTreeFExe("B:/RegistryProbe.HC.Z","Disk/Value")==11 &&
        RegWrite("Disk/Value","%d;\n",29) &&
        RegAppend("Disk/Value","%d;\n",43) &&
        DocTreeFExe("B:/RegistryProbe.HC.Z","Disk/Value")==43) res|=64;
    sys_registry_doc=registry;
    DocDel(drive_doc);
    Del("B:/RegistryProbe.HC.Z",,,FALSE);
  }
  "Registry probe %X flags %d\n",res,old_flags;
}

RegistryProbe;
