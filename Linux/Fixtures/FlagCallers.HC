// Terry A. Davis's Adam commands scan their defaults before the user's
// flags. A bad word stops ScanFlags after any earlier bit changes.
U8 *flag_commands[31]={
  "Who","GodInit","Find","Merge","F","R","FD","RD",
  "DelTree","Touch","ZipRep","Collapse","LineRep","LinkChk",
  "NewFiles","Words","LongLines","SU","S2T","ToDolDoc",
  "FF","Zip","Unzip","Size","SizeRep","DocOpt","GR2MV",
  "GR2BMPLst","TouchFile","Touch","FilesFind"
};
I64 flag_tags,flag_frames,flag_stack,flag_args;

Bool FlagSite(U8 *pc,U8 *name)
{
  I64 off;
  CHash *sym;
  if (!pc || !ChkPtr(name)) return FALSE;
  sym=FunSegFind(pc,&off);
  if (!sym || !ChkPtr(sym)) return FALSE;
  if (!ChkPtr(sym->str) || off<=0) return FALSE;
  return !StrCmp(sym->str,name);
}

Bool FlagFrame(I64 k,I64 cmd)
{
  U8 **p=Fs->except_callers;
  if (cmd<0 || cmd>=31) return FALSE;
  if (k<30 && !FlagSite(*p++,"ScanFlags")) return FALSE;
  if (k>=39 && !FlagSite(*p++,"FilesFind")) return FALSE;
  if (cmd==18 && !FlagSite(*p++,"SU")) return FALSE;
  if (4<=cmd<=7 && !FlagSite(*p++,"Find")) return FALSE;
  if (cmd==29 && !FlagSite(*p++,"TouchFile")) return FALSE;
  return FlagSite(*p++,flag_commands[cmd]) && FlagSite(*p++,"FlagRequest") &&
         FlagSite(*p,"FlagCallers");
}

U0 FlagArgs(I64 k,I64 cmd,U8 *fl)
{
  I64 *bp=Fs->except_rbp,*scan;
  if (!bp || !ChkPtr(bp)) return;
  scan=*bp;
  if (ChkPtr(scan) && scan[4]==fl && ChkPtr(scan[2])) {
    if (cmd>=28) {
      if (Bt(scan[2],1)) Bts(&flag_args,k);
    } else if (Bt(scan[2],23))
      Bts(&flag_args,k);
  }
}

Bool FlagStack()
{
  I64 i,*bp=Fs->except_rbp;
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    if (FlagSite(bp[1],"FlagCallers")) return TRUE;
    bp=*bp;
  }
  return FALSE;
}

U0 FlagRequest(I64 k,U8 *path)
{
  I64 noreg cmd=k,err=0,expect='ScanFlag';
  U8 *mask="B:/FlagNothing.XYZ",*fl="+lb+NoFlag",*attr="+H+NoAttr";
  if (k==28 || k==29) fl=attr;
  // Try a valid bit outside the command's supported mask after the
  // unknown words. Cases 39 through 53 pass it down to FilesFind.
  if (k>=30) {
    expect='FUF';
    if (k>30) cmd=k-31;
    if (!cmd) fl="+d";
    else fl="+p";
  }
  try {
    switch (cmd) {
      case 0: Who(fl); break;
      case 1: GodInit(mask,fl); break;
      case 2: Find("F",mask,fl); break;
      case 3: Merge(mask,mask,fl); break;
      case 4: F("F",fl); break;
      case 5: R("F","X",fl); break;
      case 6: FD("F",fl); break;
      case 7: RD("F","X",fl); break;
      case 8: DelTree(mask,fl); break;
      case 9: Touch(mask,,fl); break;
      case 10: ZipRep(mask,fl); break;
      case 11: Collapse(mask,,fl); break;
      case 12: LineRep(mask,fl); break;
      case 13: LinkChk(mask,fl); break;
      case 14: NewFiles(mask,,fl); break;
      case 15: Words(mask,,fl); break;
      case 16: LongLines(mask,,fl); break;
      case 17: SU(mask,0,fl); break;
      case 18: S2T(mask,fl); break;
      case 19: ToDolDoc(mask,fl); break;
      case 20: FF(mask,fl); break;
      case 21: Zip(mask,fl); break;
      case 22: Unzip(mask,fl); break;
      case 23: Size(mask,fl); break;
      case 24: SizeRep(mask,fl); break;
      case 25: DocOpt(mask,fl); break;
      case 26: GR2MV(,mask,fl); break;
      case 27: GR2BMPLst(mask,fl); break;
      case 28: TouchFile(path,attr); break;
      case 29: Touch(path,attr); break;
      case 30: FilesFind(mask,FUF_PUBLIC); break;
    }
  } catch {
    err=Fs->except_ch;
    if (k<30) FlagArgs(k,cmd,fl);
    if (FlagStack) Bts(&flag_stack,k);
    Fs->catch_except=TRUE;
  }
  if (err==expect) {
    Bts(&flag_tags,k);
    if (FlagFrame(k,cmd)) Bts(&flag_frames,k);
  }
}

// A directory can contribute a second Size1 or SizeRep1 frame before
// the compressed file's drive is looked up. Even rounding reads the header.
U8 *drive_commands[24]={
  "TouchFile","Size1","Size1","Size1","SizeRep1","SizeRep1","FileFind",
  "DirContextNew","IsDir","DelTree","FilesFind","Touch","Size","FF",
  "Zip","Unzip","LineRep","SizeRep","SU","S2T","Words","GR2MV","GR2BMPLst","Merge"
};
I64 drive_tags,drive_frames,drive_stack;

Bool DriveFrame(I64 k)
{
  U8 **p=Fs->except_callers;
  if (k!=6 && !FlagSite(*p++,"Let2Drv")) return FALSE;
  if (k>7 && !FlagSite(*p++,"DirContextNew")) return FALSE;
  if (k==3 && !FlagSite(*p++,"Size1")) return FALSE;
  if (k==5 && !FlagSite(*p++,"SizeRep1")) return FALSE;
  if (k==9 && !FlagSite(*p++,"IsDir")) return FALSE;
  if (k>10 && !FlagSite(*p++,"FilesFind")) return FALSE;
  if (k==19 && !FlagSite(*p++,"SU")) return FALSE;
  return FlagSite(*p++,drive_commands[k]) && FlagSite(*p++,"DriveRequest") &&
         FlagSite(*p,"FlagCallers");
}

U0 DriveRequest(I64 k)
{
  I64 noreg err=0,flags=FUF_EXPAND;
  U8 *mask="?:/FlagNothing.XYZ";
  CDirEntry de,parent;
  MemSet(&de,0,sizeof(CDirEntry));
  de.full_name="?:/Bad.TXT.Z";
  StrCpy(de.name,"Bad.TXT.Z");
  de.size=512;
  MemSet(&parent,0,sizeof(CDirEntry));
  parent.attr=RS_ATTR_DIR;
  parent.sub=&de;
  try {
    switch (k) {
      case 0: TouchFile(mask,"+?"); break;
      case 1: Size1(&de,&flags,0); break;
      case 2: Size1(&de,&flags,512); break;
      case 3: Size1(&parent,&flags,0); break;
      case 4: SizeRep1(&de,&flags); break;
      case 5: SizeRep1(&parent,&flags); break;
      case 6: FileFind(mask,,FUF_RECURSE); break;
      case 7: DirContextNew(mask); break;
      case 8: IsDir(mask); break;
      case 9: DelTree(mask); break;
      case 10: FilesFind(mask); break;
      case 11: Touch(mask); break;
      case 12: Size(mask); break;
      case 13: FF(mask); break;
      case 14: Zip(mask); break;
      case 15: Unzip(mask); break;
      case 16: LineRep(mask); break;
      case 17: SizeRep(mask); break;
      case 18: SU(mask,0); break;
      case 19: S2T(mask); break;
      case 20: Words(mask); break;
      case 21: GR2MV(,mask); break;
      case 22: GR2BMPLst(mask); break;
      case 23: Merge(mask,mask); break;
    }
  } catch {
    err=Fs->except_ch;
    if (FlagStack) Bts(&drive_stack,k);
    Fs->catch_except=TRUE;
  }
  if (k==6 && err=='FUF' || k!=6 && err=='Drv') {
    Bts(&drive_tags,k);
    if (DriveFrame(k)) Bts(&drive_frames,k);
  }
}

U0 FlagCallers()
{
  I64 i;
  U8 *path="B:/FlagTest.TXT";
  CDirEntry de;
  Bool old=Silent(TRUE);
  flag_tags=flag_frames=flag_stack=flag_args=0;
  if (!FileFind(path) && FileWrite(path,"data",4)) {
    for (i=0;i<54;i++) FlagRequest(i,path);
    if (FileFind(path,&de)) {
      if (!(de.attr&RS_ATTR_HIDDEN) && de.size==4) flag_args|=1<<30;
      Free(de.full_name);
    }
    Del(path,,,FALSE);
  }
  drive_tags=drive_frames=drive_stack=0;
  for (i=0;i<24;i++) DriveRequest(i);
  Silent(old);
  "Flag callers %X %X %X %X DONE\n",flag_tags,flag_frames,flag_stack,flag_args;
  "Drive callers %X %X %X DONE\n",drive_tags,drive_frames,drive_stack;
}
FlagCallers;

U0 FlagNames()
{
  I64 i,res=0,bits[2];
  U8 buf[136],*s=buf+1,*names="A\0B\0@Bee\0Block\0B\0r\0R\0";
  if (LstMatch("B",names)==1) res|=1;
  if (LstMatch("Bee",names)==1) res|=2;
  if (LstMatch("Bl",names)==2) res|=4;
  if (LstMatch("Be",names)==1) res|=8;
  if (LstMatch("R",names)==5) res|=16;
  if (LstMatch("R",names,LMF_IGNORE_CASE)==4) res|=32;
  if (LstMatch("o","X\0one\0only\0o\0")==3) res|=64;
  if (LstMatch("o","X\0one\0only\0")==-2) res|=128;
  if (LstMatch("o","X\0one\0",LMF_EXACT)==-1) res|=256;
  if (LstMatch("o","X\0one\0")==1) res|=512;
  if (LstMatch("a","X\0@a\0a\0")==0) res|=1024;
  if (LstMatch("Q",names)==-1) res|=2048;
  MemSet(buf,0,sizeof(buf));
  for (i=0;i<65;i++) s[2*i]='x';
  s[130]=0x81;
  if (LstMatch(s+130,s)==65) res|=4096;
  s[130]='f';
  bits[0]=bits[1]=0;
  ScanFlags(bits,s,"+x+f-x");
  if (!bits[0] && bits[1]==2) res|=8192;
  s[2]='f';
  ScanFlags(bits,s,"+f");
  if (bits[0]==2 && bits[1]==2) res|=16384;
  if (LstMatch("f",s+131)==-1) res|=32768;
  "Flag names %X DONE\n",res;
}
FlagNames;
