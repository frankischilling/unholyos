// Terry A. Davis's Sup1Blog scripts look for an HTML page and the saved
// result of an editor macro. Use a private Home and supply three records
// in the intermediate format so the test makes no network requests.
Bool PaintingFile(U8 *name,U8 *expected)
{
  I64 n;
  U8 *data=FileRead(name,&n);
  Bool ok=data && n==StrLen(expected) && !MemCmp(data,expected,n);
  Free(data);
  return ok;
}

I64 PaintingsEqualProbe()
{
  I64 bits=0;
  U8 *titles="#xxxA00000!123456Moon (Top Painting 20/1000)\n"
             "#xxxB00000!123456Sun (Top Painting 7/1000)\n"
             "#xxxC00000!123456Sun (Top Painting 7/1000)\n"
             "#xxxD00000!123456Sky (Top Painting 3/1000)\n"
             "#xxxE00000!123456Moon (Top Painting 20/1000)\n"
             "#xxxF00000!123456Sun (Top Painting 7/1000)\n"
             "#xxxG00000!123456Sky (Top Painting 3/1000)\n"
             "#xxxH00000!123456Moon (Top Painting 20/1000)\n",
     *sorted="#0003 Sky\nD00000\n#0003 Sky\nG00000\n"
             "#0007 Sun\nF00000\n#0007 Sun\nB00000\n#0007 Sun\nC00000\n"
             "#0020 Moon\nH00000\n#0020 Moon\nA00000\n#0020 Moon\nE00000\n",
     *links="#001 Sky\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=D00000\n"
            "#002 Sky\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=G00000\n"
            "#003 Sun\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=F00000\n"
            "#004 Sun\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=B00000\n"
            "#005 Sun\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=C00000\n"
            "#006 Moon\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=H00000\n"
            "#007 Moon\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=A00000\n"
            "#008 Moon\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=E00000\n";
  // Sort compares only each heading, while moving its two-line record.
  // Kernel/QSort.HC gives these equal keys the order D,G,F,B,C,H,A,E.
  if (FileWrite("~/Paintings1.DD.Z",titles,StrLen(titles))) bits|=1;
  if (ExePrint("Main;")==16) bits|=2;
  if (PaintingFile("~/Paintings1.DD.Z",titles)) bits|=4;
  if (PaintingFile("~/Paintings2.DD.Z",sorted)) bits|=8;
  if (PaintingFile("~/Paintings3.DD.Z",links)) bits|=16;
  if (ExePrint("Main;")==16 && PaintingFile("~/Paintings2.DD.Z",sorted) &&
      PaintingFile("~/Paintings3.DD.Z",links)) bits|=32;
  return bits;
}

I64 PaintingsProbe(U8 *part1,U8 *part2)
{
  I64 bits=0,equal=0,n;
  U8 *home,*dir,*log,
     *titles="#xxxABCDEF!123456Moon (Top Painting 42/1000)\n"
             "illegible\n#xxxFGHIJK!123456Sun (Top Painting 7/1000)\n"
             "#xxx123456!123456Sky (Top Painting 125/1000)\n",
     *sorted="#0007 Sun\nFGHIJK\n#0042 Moon\nABCDEF\n#0125 Sky\n123456\n",
     *links="#001 Sun\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=FGHIJK\n"
            "#002 Moon\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=ABCDEF\n"
            "#003 Sky\nhttp://en.most-famous-paintings.com/"
            "MostFamousPaintings.nsf/A?Open&amp;A=123456\n";
  Bool raw;
  CDoc *saved=Fs->put_doc,*doc;
  if (Let2Drv('B')->bd->type!=BDT_RAM || !DirMk("B:/Gallery")) return 0;
  home=StrNew(blkdev.home_dir);
  dir=DirCur;
  HomeSet("B:/Gallery");
  Fs->put_doc=doc=DocNew;
  raw=Raw(OFF);
  try {
    // Load the original entry point without opening the default D drive.
    ExeFile2(part1,CCF_JUST_LOAD);
    if (HashFind("Paintings1",Fs->hash_table,HTT_FUN)) bits|=1;
    ExePrint("Main(\"B:/Gallery/Missing.html\");");
    log=DocSave(doc);
    if (StrMatch("First, save the webpage",log)) bits|=2;
    Free(log);
    n=StrLen(titles);
    if (FileWrite("~/Paintings1.DD.Z",titles,n)) bits|=4;
    if (ExeFile2(part2)==6) bits|=8;
    if (PaintingFile("~/Paintings1.DD.Z",titles)) bits|=16;
    if (PaintingFile("~/Paintings2.DD.Z",sorted)) bits|=32;
    if (PaintingFile("~/Paintings3.DD.Z",links)) bits|=64;
    log=DocSave(doc);
    if (StrMatch("Res:3",log) && StrMatch("Res:6",log)) bits|=128;
    Free(log);
    equal=PaintingsEqualProbe;
  } catch {
    Fs->catch_except=TRUE;
    bits=0;
  }
  Raw(raw);
  Fs->put_doc=saved;
  DocDel(doc);
  Cd(dir);
  HomeSet(home);
  Free(dir);
  Free(home);
  DelTree("B:/Gallery");
  "Equal paintings %X DONE\n",equal;
  return bits;
}

if (FileFind("B:/Paintings1.HC"))
  "Paintings %X DONE\n",PaintingsProbe("B:/Paintings1.HC","B:/Paintings2.HC");
else
  "Paintings %X DONE\n",PaintingsProbe("::/Home/Supplemental/Sup1Blog/Paintings1.HC.Z",
                                     "::/Home/Supplemental/Sup1Blog/Paintings2.HC.Z");
