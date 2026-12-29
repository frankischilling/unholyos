// Compare Terry A. Davis's DskFind.HC, FileSysRedSea.HC and FileSysFAT.HC.
// Use a disposable volume. Leave the caller's parent record opaque.
Bool WalkStack(I64 m,Bool fat)
{
  I64 i,n=0,*bp=Fs->except_rbp,off;
  CHash *h;
  U8 *sites[12],*raw;
  if (fat) raw="FAT32FilesFind";
  else raw="RedSeaFilesFind";
  if (m==31 || m==32) {
    sites[n++]="DrvChk";
    if (m==32) {
      sites[n++]="Let2Drv";
      sites[n++]="DirContextNew";
    }
  } else if (m!=23) {
    if (24<=m<=26 || 33<=m<=35) {
      sites[n++]="Let2Drv";
      sites[n++]="BlkDevInit";
    }
    if (m!=21 && m!=22) {
      sites[n++]="BlkRead";
      if (fat) {
        sites[n++]="ClusBlkRead";
        sites[n++]="ClusRead";
      }
    }
    if (39<=m<=41) sites[n++]=raw;
    sites[n++]=raw;
  }
  if (m%3 && m!=23 && m!=32) sites[n++]="FilesFind2";
  if (m%3==2) sites[n++]="FilesFind";
  sites[n++]="WalkOne";
  sites[n++]="DirectoryWalk";
  for (i=0;i<n && i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    h=FunSegFind(bp[1],&off);
    if (!h || !ChkPtr(h) || !h->str || !ChkPtr(h->str) || off<=0 ||
        StrCmp(h->str,sites[i])) return FALSE;
    bp=*bp;
  }
  return TRUE;
}

// Each letter names a leaf or directory in depth-first order.
// P and U stand for the current and parent directory.
U8 *WalkOrder(I64 m,Bool fat)
{
  switch (m) {
    case 0: case 15:
      if (fat) return "ZRA";
      return "ZRAUP";
    case 1: case 2: case 16: case 17:
      if (fat) return "AZR";
      return "PUAZR";
    case 3: case 9: case 36: return "ZRAGBD";
    case 4: case 5: case 37: case 38: return "ABDGZR";
    case 6: return "RAGB";
    case 7: case 8: return "GR";
    case 10: case 11: return "ABRGDZ";
    case 12:
      if (fat) return "A";
      return "AUP";
    case 13: case 14:
      if (fat) return "A";
      return "PUA";
    case 42...44: return "ABD";
    case 45: return "GBD";
    case 46: case 47: return "BDG";
    case 48: return "DUP";
    case 49: case 50: return "PUD";
  }
  return "";
}

Bool WalkNodes(CDirEntry *de,CDirEntry *up,I64 m,Bool fat,U8 **order)
{
  U8 *path,*p,*leaf;
  I64 ch,attr,size;
  while (de) {
    if (!**order || !de->full_name) return FALSE;
    ch=**order;
    (*order)++;
    attr=0;
    if (!fat) attr=RS_ATTR_CONTIGUOUS;
    if (ch=='A' || ch=='B' || ch=='U' || ch=='P') {
      attr|=RS_ATTR_DIR;
      size=BLK_SIZE;
      if (ch=='U' || fat && (ch=='P' || m<=2 || 12<=m<=17)) size=0;
    } else if (ch=='Z') size=3;
    else size=4;
    switch (ch) {
      case 'Z': path="A:/Zeta.BIN";break;
      case 'R': path="A:/Root.TXT";break;
      case 'A': path="A:/Alpha";break;
      case 'B': path="A:/Alpha/Beta";break;
      case 'G': path="A:/Alpha/Gamma.TXT";break;
      case 'D': path="A:/Alpha/Beta/Deep.txt";break;
      case 'U':
        if (m<48) path="A:/..";
        else path="A:/Alpha/Beta/..";
        break;
      case 'P':
        if (m<48) path="A:/.";
        else path="A:/Alpha/Beta/.";
        break;
      default: return FALSE;
    }
    leaf=path;
    for (p=path;*p;p++)
      if (*p=='/') leaf=p+1;
    if (de->attr!=attr || de->size!=size || StrCmp(de->full_name,path) ||
        StrCmp(de->name,leaf)) return FALSE;
    if ((m==7 || m==8 || m==10 || m==11) && (ch=='G' || ch=='D' || ch=='B')) {
      if (!de->parent || de->sub) return FALSE;
    } else if (de->parent!=up) return FALSE;
    if (de->sub && !WalkNodes(de->sub,de,m,fat,order)) return FALSE;
    de=de->next;
  }
  return TRUE;
}

I64 walk_switches[51]={
  2,2,4,18,18,20,18,18,20,18,18,20,2,2,4,2,2,2,
  2,2,2,0,0,0,2,2,4,2,2,4,2,0,0,2,2,2,
  18,18,18,8,8,10,18,18,20,10,10,20,2,2,20
};

I64 WalkOne(CDrv *dv,I64 m,Bool fat)
{
  I64 size=dv->size,root=dv->root_clus,drive=dv->dv_signature;
  I64 u,rf=GetRFlags,noreg stop=0,noreg chain=0,noreg exc=0,noreg ds=-42;
  I64 rsp=GetRSP,bits=0,yields=walk_switches[m],f=0,j=m%3,k=m/3;
  U8 let=dv->bd->first_drv_let,*name="*",*full="A:/*",*path="/",*order;
  CDirEntry parent,*d=NULL;
  CDirEntry *(*ff)(U8 *,I64,CDirEntry *,I64 *),*(*rfnd)(U8 *,I64,CDirEntry *),*(*find2)(U8 *,I64);
  Bool silent=Silent(TRUE),restore=FALSE,fail=(18<=m<=35 && m!=30 || 39<=m<=41);
  CDoc *doc;
  ff=&FAT32FilesFind;
  rfnd=&RedSeaFilesFind;
  find2=&FilesFind2;
  MemSet(&parent,7,sizeof(CDirEntry));
  if (k==1) f=FUF_RECURSE;
  if (k==2) {
    f=FUF_RECURSE|FUF_JUST_FILES;
    name="*.TXT";
    full="A:/*.TXT";
  }
  if (k==3) f=FUF_RECURSE|FUF_FLATTEN_TREE|FUF_CLUS_ORDER;
  if (k==4) f=FUF_JUST_DIRS;
  if (k==5 || k==6 || k==11 || k==12) DrvLock(dv);
  if (k==6 || k==9) dv->size=0;
  if (k==7) f=FUF_DEL;
  if (k==8 || k==11) dv->bd->first_drv_let='!';
  if (m==30) name="Absent.*";
  if (m==31 || m==32) dv->dv_signature=0;
  if (k==12) f=FUF_RECURSE;
  if (k==13) {
    f=FUF_RECURSE;
    dv->size=Clus2Blk(dv,root)+1;
    path="/Alpha";
  }
  if (k==14) {
    name="*.txt";
    full="A:/*.txt";
    f=FUF_RECURSE;
  }
  if (k==15) {
    Cd("Alpha");
    path="/Alpha";
    full="A:/Alpha/*";
    f=FUF_RECURSE;
  }
  if (k==16) {
    Cd("Alpha/Beta");
    path="/Alpha/Beta";
    full="A:/Alpha/Beta/*";
  }
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  CLI
  if (fail && Fs!=adam_task && !IsSingleUser) {
    TaskWait(adam_task);
    yields++;
  }
  u=Fs->swap_cnter;
  try {
    if (j==2) d=FilesFind(full,f);
    else if (j==1) d=(*find2)(name,f);
    else if (fat) d=(*ff)(name,f,&parent,&ds);
    else d=(*rfnd)(name,f,&parent);
  } catch {
    stop=Fs->swap_cnter;
    Fs->catch_except=TRUE;
    exc=Fs->except_ch;
    chain=WalkStack(m,fat);
  }
  if (exc) u=stop-u;
  else u=Fs->swap_cnter-u;
  SetRFlags(rf);
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  Silent(silent);
  dv->size=size;
  dv->dv_signature=drive;
  dv->bd->first_drv_let=let;
  order=WalkOrder(m,fat);
  if (GetRSP==rsp && !dv->owning_task && !dv->bd->owning_task &&
      !dv->locked_flags && !dv->bd->locked_flags && Fs->cur_dv==dv &&
      !StrCmp(Fs->cur_dir,path) && (fat && !j && !fail && ds==BLK_SIZE ||
      (!fat || j || fail) && ds==-42)) {
    if (j) {
      if (WalkNodes(d,NULL,m,fat,&order) && !*order) bits|=1;
    } else if (WalkNodes(d,&parent,m,fat,&order) && !*order) bits|=1;
  }
  if (u==yields) bits|=2;
  if (!fail && !exc || chain && (k==7 && exc=='FUF' || k!=7 && exc=='Drv')) bits|=4;
  if (dv->owning_task) DrvUnlock(dv);
  DirTreeDel(d);
  Cd("A:/");
  return bits;
}

U0 DirectoryWalk()
{
  CBlkDev *bd;
  CDrv *dv;
  U8 *saved=DirCur,*data=CAlloc(2048*BLK_SIZE);
  U0 (*fmt)(U8,Bool);
  I64 i,j,bits,state[2],swaps[2],frames[2];
  fmt=&FAT32Fmt;
  if (DrvNextFreeLet('A')!='A') throw('Drive');
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->max_blk=2047;
  bd->RAM_dsk=data;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv('A')) throw('RAM');
  dv=Fs->cur_dv;
  for (j=0;j<2;j++) {
    if (j) (*fmt)('A',TRUE);
    DirMk("Alpha");
    DirMk("Alpha/Beta");
    FileWrite("Root.TXT","Root",4);
    FileWrite("Alpha/Gamma.TXT","File",4);
    FileWrite("Alpha/Beta/Deep.txt","Deep",4);
    FileWrite("Zeta.BIN","Bin",3);
    state[j]=swaps[j]=frames[j]=0;
    for (i=0;i<51;i++) {
      bits=WalkOne(dv,i,j);
      if (bits&1) Bts(&state[j],i);
      if (bits&2) Bts(&swaps[j],i);
      if (bits&4) Bts(&frames[j],i);
    }
  }
  Cd(saved);
  BlkDevDel(bd);
  Free(saved);
  Free(data);
  "Directory walk %X %X %X %X\n",state[0],state[1],swaps[0],swaps[1];
  "Walk frames %X %X DONE\n",frames[0],frames[1];
}

DirectoryWalk;
