// Terry A. Davis's DskDirB.HC calls these after resolving the parent.
// Fat32WholeProbe has already mounted the private test disk.
U0 DirLookupProbe()
{
  Bool (*fat)(U8 *,I64),(*red)(U8 *,I64);
  CDrv *old=Fs->cur_dv,*c=Let2Drv('C',FALSE),*t=Let2Drv('T',FALSE);
  U8 *dir=Fs->cur_dir,*stk=GetRSP;
  I64 bits=0;
  Bool silent=Silent(TRUE);
  fat=&FAT32Cd;
  red=&RedSeaCd;
  if (c && t) {
    Fs->cur_dv=c;
    if ((*fat)("SUB",c->root_clus)) bits|=1;
    if (!(*fat)("FRAG.BIN",c->root_clus)) bits|=2;
    if (!(*fat)("SUB",3)) bits|=4;
    if (!(*red)("SUB",c->root_clus) && Fs->cur_dv==c) bits|=8;
    Fs->cur_dv=t;
    if ((*red)("Home",t->root_clus)) bits|=16;
    if (!(*red)("NO_SUCH",t->root_clus)) bits|=32;
    if (!(*fat)("Home",t->root_clus) && Fs->cur_dv==t) bits|=64;
    Fs->cur_dv=old;
  }
  Silent(silent);
  if (Fs->cur_dir==dir && GetRSP==stk) bits|=128;
  "Directory lookups %X DONE\n",bits;
}

DirLookupProbe;
