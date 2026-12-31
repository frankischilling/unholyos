// Follow the heap calls from Terry A. Davis's DskISORedSea.HC,
// ADskA.HC, DskCopy.HC and Compress.HC on a private RAM drive.
CTask *ic_owner;
I64 ic_n,ic_get,ic_checked,ic_len[4096],ic_site[4096][10];

Bool ic_args;
I64 ic_words[512][4];

U0 IcAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==ic_owner && ic_n<4096) {
    j=ic_n++;
    bp=*bp;
    ic_len[j]=bp[2];
    if (ic_args && j<512 && bp[2]==sizeof(CExcept)) {
      bp=*bp;
      bp=*bp;
      for (i=0;i<4;i++) ic_words[j][i]=bp[i+2];
    }
    ic_site[j][0]=p;
    for (i=1;i<10;i++) ic_site[j][i]=Caller(i);
  }
}

U0 IcFree(U8 *p)
{
  I64 i,j;
  if (Fs==ic_owner && ic_n<4096) {
    j=ic_n++;
    ic_len[j]=-1;
    ic_site[j][0]=p;
    for (i=1;i<10;i++) ic_site[j][i]=Caller(i);
  }
}

U8 *IcName(I64 j,I64 i)
{
  I64 off;
  CHash *h=FunSegFind(ic_site[j][i],&off);
  if (h && h->str && off>0 && ChkPtr(h->str)) return h->str;
  return "";
}

Bool IcCopy(U8 *name)
{
  return !StrCmp(name,"CopyTree") || !StrCmp(name,"CopyTree2") ||
         !StrCmp(name,"RedSeaISO9660Stage1") ||
         !StrCmp(name,"CopySingle") || !StrCmp(name,"CopySingleZ");
}

// Include the first level of helpers and the compression and partial
// sector calls within CopySingleZ. Leave unrelated drive activity out.
I64 IcNext()
{
  I64 j;
  U8 *a,*b;
  while (ic_get<ic_n) {
    j=ic_get++;
    a=IcName(j,2);
    if (IcCopy(a)) return j;
    b=IcName(j,3);
    if (IcCopy(b) || !StrCmp(IcName(j,4),"CopySingleZ")) return j;
    if ((!StrCmp(b,"BlkWrite") || !StrCmp(b,"ArcCtrlNew")) && !StrCmp(IcName(j,5),"FileWrite") &&
        !StrCmp(IcName(j,6),"CopySingleZ")) return j;
    if (!StrCmp(b,"CompressBuf") && !StrCmp(IcName(j,4),"FileWrite") &&
        !StrCmp(IcName(j,5),"CopySingleZ")) return j;
  }
  return -1;
}

Bool IcMatch(U8 *path,...)
{
  I64 i,j,k,n;
  U8 *p,*name;
  for (i=0;i<argc;i++) {
    j=IcNext;
    if (j<0 || ic_len[j]!=argv[i]) return FALSE;
    // ArcCtrlDel frees the empty expansion stack before the control.
    if ((!ic_site[j][0])!=(!i && !StrCmp(IcName(j,2),"ArcCtrlDel"))) return FALSE;
    if (ic_len[j]<0) {
      if (StrCmp(IcName(j,1),"Free")) return FALSE;
    } else if (StrCmp(IcName(j,1),"MAlloc")) return FALSE;
    k=2;
    p=path;
    while (*p) {
      if (k>=9) return FALSE;
      name=IcName(j,k++);
      n=StrLen(name);
      if (!n || StrNCmp(name,p,n)) return FALSE;
      p+=n;
      if (*p && *p++!=' ') return FALSE;
    }
    if (StrCmp(IcName(j,k),"IcImages")) return FALSE;
    ic_checked++;
  }
  return TRUE;
}

Bool IcFrames()
{
  if (!IcMatch("DirNameAbs CopyTree RedSeaISO",
               -1,9,9,-1,10,-1,-1,-1,-1,-1,3,3,-1,4,-1,-1,-1,-1)) return FALSE;
  if (!IcMatch("CopyTree RedSeaISO",-1,-1)) return FALSE;
  if (!IcMatch("DirContextNew CopyTree RedSeaISO",11,11,-1,-1,-1)) return FALSE;
  if (!IcMatch("DirCur CopyTree RedSeaISO",10)) return FALSE;
  if (!IcMatch("DirContextDel CopyTree RedSeaISO",-1,-1,-1)) return FALSE;
  if (!IcMatch("DirContextNew CopyTree RedSeaISO",5,5,-1,-1,-1)) return FALSE;
  if (!IcMatch("DirCur CopyTree RedSeaISO",4)) return FALSE;
  if (!IcMatch("CopyTree2 CopyTree RedSeaISO",17)) return FALSE;
  if (!IcMatch("DirMk CopyTree2 CopyTree RedSeaISO",-1)) return FALSE;
  if (!IcMatch("CopyTree2 CopyTree2 CopyTree RedSeaISO",
               25)) return FALSE;
  if (!IcMatch("FileNameAbs CopySingle CopyTree2 CopyTree2 CopyTree RedSeaISO",
               22,-1,22,-1,-1,-1,15,-1,15,-1,-1,-1)) return FALSE;
  if (!IcMatch("CopySingle CopyTree2 CopyTree2 CopyTree RedSeaISO",
               -1,-1,128*BLK_SIZE)) return FALSE;
  if (!IcMatch("FOpen CopySingle CopyTree2 CopyTree2 CopyTree RedSeaISO",
               -1)) return FALSE;
  if (!IcMatch("Print CopySingle CopyTree2 CopyTree2 CopyTree RedSeaISO",
               -1)) return FALSE;
  if (!IcMatch("FClose CopySingle CopyTree2 CopyTree2 CopyTree RedSeaISO",
               -1,-1,-1,-1,-1,-1)) return FALSE;
  if (!IcMatch("CopySingle CopyTree2 CopyTree2 CopyTree RedSeaISO",
               -1)) return FALSE;
  if (!IcMatch("CopyTree2 CopyTree2 CopyTree RedSeaISO",
               -1)) return FALSE;
  if (!IcMatch("CopyTree2 CopyTree RedSeaISO",-1)) return FALSE;
  if (!IcMatch("DirContextDel CopyTree RedSeaISO",-1,-1,-1)) return FALSE;
  if (!IcMatch("CopyTree RedSeaISO",-1,-1)) return FALSE;
  if (!IcMatch("CAlloc RedSeaISO9660Stage1 RedSeaISO",DVD_BLK_SIZE)) return FALSE;
  if (!IcMatch("FileFind RedSeaISO9660Stage1 RedSeaISO",
               -1)) return FALSE;
  if (!IcMatch("FOpen RedSeaISO9660Stage1 RedSeaISO",-1)) return FALSE;
  if (!IcMatch("FClose RedSeaISO9660Stage1 RedSeaISO",-1,-1,-1)) return FALSE;
  if (!IcMatch("RedSeaISO9660Stage1 RedSeaISO",-1)) return FALSE;
  if (!IcMatch("FileNameAbs CopySingle",22,-1,22,-1,-1,-1,13,-1,14,-1,-1,-1)) return FALSE;
  if (!IcMatch("CopySingle",-1,-1)) return FALSE;
  if (!IcMatch("DirContextNew FileFind CopySingleZ CopySingle",
               23,23)) return FALSE;
  if (!IcMatch("DirContextNew FileFind CopySingleZ CopySingle",
               -1,-1)) return FALSE;
  if (!IcMatch("Name2DirClus FileFind CopySingleZ CopySingle",
               -1,-1)) return FALSE;
  if (!IcMatch("RedSeaFileFind FileFind CopySingleZ CopySingle",
               512)) return FALSE;
  if (!IcMatch("RedSeaFileFind FileFind CopySingleZ CopySingle",
               512)) return FALSE;
  if (!IcMatch("RedSeaFileFind FileFind CopySingleZ CopySingle",
               -1,-1)) return FALSE;
  if (!IcMatch("MStrPrint FileFind CopySingleZ CopySingle",
               -1)) return FALSE;
  if (!IcMatch("DirContextDel FileFind CopySingleZ CopySingle",
               -1,-1,-1)) return FALSE;
  if (!IcMatch("FileFind CopySingleZ CopySingle",-1)) return FALSE;
  if (!IcMatch("CopySingleZ CopySingle",-1)) return FALSE;
  if (!IcMatch("FileNameAbs FileRead CopySingleZ CopySingle",
               22)) return FALSE;
  if (!IcMatch("FileNameAbs FileRead CopySingleZ CopySingle",
               -1,22,-1,-1,-1)) return FALSE;
  if (!IcMatch("DirContextNew FileRead CopySingleZ CopySingle",
               23,23)) return FALSE;
  if (!IcMatch("DirContextNew FileRead CopySingleZ CopySingle",
               -1,-1)) return FALSE;
  if (!IcMatch("RedSeaFileRead FileRead CopySingleZ CopySingle",
               129*BLK_SIZE+1)) return FALSE;
  if (!IcMatch("DirContextDel FileRead CopySingleZ CopySingle",
               -1,-1,-1)) return FALSE;
  if (!IcMatch("FileRead CopySingleZ CopySingle",-1,-1)) return FALSE;
  if (!IcMatch("StrPrintJoin Print CopySingleZ CopySingle",
               144)) return FALSE;
  if (!IcMatch("Print CopySingleZ CopySingle",-1)) return FALSE;
  if (!IcMatch("FileNameAbs FileWrite CopySingleZ CopySingle",
               13)) return FALSE;
  if (!IcMatch("FileNameAbs FileWrite CopySingleZ CopySingle",
               -1,14,-1,-1,-1)) return FALSE;
  if (!IcMatch("DirContextNew FileWrite CopySingleZ CopySingle",
               14,14)) return FALSE;
  if (!IcMatch("DirContextNew FileWrite CopySingleZ CopySingle",
               -1,-1)) return FALSE;
  if (!IcMatch("CAlloc ArcCtrlNew CompressBuf FileWrite CopySingleZ CopySingle",
               sizeof(CArcCtrl))) return FALSE;
  if (!IcMatch("CAlloc CompressBuf FileWrite CopySingleZ CopySingle",
               65539+sizeof(CArcCompress))) return FALSE;
  if (!IcMatch("CompressBuf FileWrite CopySingleZ CopySingle",
               8909,-1)) return FALSE;
  if (!IcMatch("ArcCtrlDel CompressBuf FileWrite CopySingleZ CopySingle",
               -1,-1)) return FALSE;
  if (!IcMatch("SysTry BlkWrite RedSeaFileWrite FileWrite CopySingleZ CopySingle",
               sizeof(CExcept))) return FALSE;
  if (!IcMatch("SysUntry BlkWrite RedSeaFileWrite FileWrite CopySingleZ CopySingle",
               -1)) return FALSE;
  if (!IcMatch("FileWrite CopySingleZ CopySingle",-1)) return FALSE;
  if (!IcMatch("DirContextDel FileWrite CopySingleZ CopySingle",
               -1,-1,-1)) return FALSE;
  if (!IcMatch("FileWrite CopySingleZ CopySingle",-1)) return FALSE;
  if (!IcMatch("CopySingleZ CopySingle",-1)) return FALSE;
  return ic_n<4096 && IcNext<0;
}

U0 IcImages()
{
  U8 *dir=DirCur,*p,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],
     *data=MAlloc(65539),*sp,*disk=NULL;
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *ram=NULL;
  CDirEntry de;
  CDate stamp=Now;
  I64 i,n,tag=0,r=0,c=0,bits=0;
  Bool old=Silent(TRUE);
  ic_n=ic_get=ic_checked=0;
  if (!dv) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=2047;
    ram->RAM_dsk=disk=CAlloc(2048*BLK_SIZE);
    if (BlkDevAdd(ram,,FALSE,TRUE)==1) dv=Let2Drv('B');
  }
  if (dv && dv->bd->type==BDT_RAM && dv->fs_type==FSt_REDSEA &&
      !Let2Drv('Q',FALSE) && !FileFind("B:/IcBuild.ISO.C") &&
      !FileFind("B:/IcB.BIN.Z") && !FileFind("B:/IcRoot") &&
      !Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) && Cd("B:/") && DirMk("IcRoot")) {
    DirMk("IcRoot/Sub");
    for (i=0;i<65539;i++) data[i]=i;
    FileWrite("IcRoot/Sub/F.BIN.C",data,65539,stamp);
    sp=GetRSP;
    ic_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=&IcAlloc;
    ext[EXT_HEAPLOG_FREE]=&IcFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    try {
      r=RedSeaISO("B:/IcBuild.ISO.C","B:/IcRoot","B:/IcRoot/Sub/F.BIN.C");
      c=CopySingle("B:/IcRoot/Sub/F.BIN.C","B:/IcB.BIN.Z");
    } catch {
      tag=Fs->except_ch;
      Fs->catch_except=TRUE;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    if (!tag && sp==GetRSP && r==131 && c && !Let2Drv('Q',FALSE)) bits|=1;
    if (IcFrames) bits|=2;
    p=FileRead("B:/IcBuild.ISO.C",&n);
    if (p && n==224*BLK_SIZE && !MemCmp(p+92*BLK_SIZE,data,65539)) bits|=4;
    Free(p);
    p=FileRead("B:/IcB.BIN.Z",&n);
    if (p && n==65539 && !MemCmp(p,data,n)) bits|=8;
    Free(p);
    if (FileFind("B:/IcB.BIN.Z",&de)) {
      if (de.datetime==stamp && de.size==8909 && de.attr&RS_ATTR_COMPRESSED)
        bits|=16;
      Free(de.full_name);
    }
    DelTree("B:/IcRoot");
    Del("B:/IcBuild.ISO.C");
    Del("B:/IcB.BIN.Z");
  }
  Cd(dir);
  if (ram && ram->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(ram);
  Free(disk);
  Free(data);
  Free(dir);
  Silent(old);
  "ISO copy %X %d DONE\n",bits,ic_checked;
}
IcImages;

// FileSysFAT.HC calls ClusBlkWrite once, then BlkWrite once per
// cluster. RedSeaFileWrite writes the whole extent in one BlkWrite.
Bool IcSector(CDrv *dv,U8 *data,I64 size,Bool fat)
{
  U8 *p,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE],*sp,*name;
  I64 j,tag=0,c=0,k,n,off=0,chains=0,blocks=(size+BLK_SIZE-1)/BLK_SIZE;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) return FALSE;
  ic_owner=Fs;
  ic_n=0;
  ic_args=TRUE;
  sp=GetRSP;
  ext[EXT_HEAPLOG_MALLOC]=&IcAlloc;
  ext[EXT_HEAPLOG_FREE]=&IcFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  try {
    c=FileWrite("Tail.BIN",data,size);
  } catch {
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=m;
  ext[EXT_HEAPLOG_FREE]=f;
  ic_args=FALSE;
  if (tag || !c || sp!=GetRSP || ic_n>=512 ||
      dv->owning_task || dv->bd->owning_task) return FALSE;
  for (j=0;j<ic_n;j++) {
    if (ic_len[j]!=sizeof(CExcept) || StrCmp(IcName(j,2),"SysTry")) goto next;
    name=IcName(j,3);
    if (!StrCmp(name,"ClusBlkWrite") && !StrCmp(IcName(j,4),"FAT32FileWrite")) {
      if (ic_words[j][0]!=dv || ic_words[j][1]!=data || ic_words[j][2]!=c ||
          ic_words[j][3]!=blocks || off) return FALSE;
      chains++;
    }
    if (StrCmp(name,"BlkWrite")) goto next;
    k=4;
    if (fat) {
      if (StrCmp(IcName(j,k++),"ClusBlkWrite") ||
          StrCmp(IcName(j,k++),"FAT32FileWrite")) goto next;
    } else if (StrCmp(IcName(j,k++),"RedSeaFileWrite")) goto next;
    n=blocks-off;
    if (fat && n>dv->spc) n=dv->spc;
    if (n<=0 || StrCmp(IcName(j,k++),"FileWrite") ||
        StrCmp(IcName(j,k),"IcSector") ||
        ic_words[j][0]!=dv || ic_words[j][1]!=data+off*BLK_SIZE ||
        ic_words[j][3]!=n) return FALSE;
    off+=n;
next:
  }
  p=FileRead("Tail.BIN",&n);
  j=p && n==size && !MemCmp(p,data,size) && chains==fat && off==blocks;
  Free(p);
  Del("Tail.BIN");
  return j;
}

I64 IcTails(Bool fat)
{
  I64 i,letter=DrvNextFreeLet('A'),bits=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  U8 *saved=DirCur,*ram,*buf=MAlloc(5*BLK_SIZE+1);
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
  if (fat) (*fmt)(letter,TRUE);
  for (i=0;i<=5*BLK_SIZE;i++) buf[i]=i*31;
  if (IcSector(Fs->cur_dv,buf+1,1,fat)) bits|=1;
  if (IcSector(Fs->cur_dv,buf+1,511,fat)) bits|=2;
  if (IcSector(Fs->cur_dv,buf+1,512,fat)) bits|=4;
  if (IcSector(Fs->cur_dv,buf+1,513,fat)) bits|=8;
  if (IcSector(Fs->cur_dv,buf+1,2051,fat)) bits|=16;
  if (IcSector(Fs->cur_dv,buf,2051,fat)) bits|=32;
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(buf);
  Free(saved);
  return bits;
}

U0 IcWrites()
{
  Bool old=Silent(TRUE);
  I64 a=IcTails(FALSE),b=IcTails(TRUE);
  Silent(old);
  "ISO sectors %X %X DONE\n",a,b;
}
IcWrites;
