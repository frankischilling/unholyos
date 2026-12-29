// The optional account sources expect site and directory definitions from Home.
#define PERSONAL_WEB "https://example.invalid"
#define BLOG_BASE "/AccountBlog"
#define BLOG_LOCAL_BASE "B:" BLOG_BASE
#define BLOG_WEB_BASE "B:/LocalCopy"
#define DAILY_BASE "/Today"

#include "~/TOS/TOSNIST"
#include "~/TOS/TOSToHtml"
#include "~/TOS/TOSBlog"
#include "~/TOS/TOSHolySpirit"
#include "~/TOS/TOSIns"

Bool AccountRAM()
{
  CBlkDev *bd;
  if (Let2Drv('B',FALSE))
    return Let2Drv('B')->bd->type==BDT_RAM;
  bd=BlkDevNextFreeSlot('B',BDT_RAM);
  bd->max_blk=2047;
  return BlkDevAdd(bd,,FALSE,TRUE)==1;
}

I64 AccountBlog(CDate dt)
{
  I64 mask=0;
  CDC *dc;
  U8 *p;
  DirMk(BLOG_LOCAL_BASE);
  if (!StrCmp(BlogLocalFile(dt),BLOG_LOCAL_BASE "/2017February/"
        INS_REG_PERSONAL_INITIALS "170212.DD.Z") &&
      FileFind(BLOG_LOCAL_BASE "/2017February",,FUF_JUST_DIRS) &&
      !StrCmp(BlogWebFile(dt),BLOG_WEB_BASE "/2017February/"
        INS_REG_PERSONAL_INITIALS "170212.DD.Z"))
    mask|=1;
  dc=DCNew(16,2);
  dc->color=RED;
  GrPlot(dc,2,1);
  BlogDCImgWrite(dc,dt);
  DCDel(dc);
  if (dc=BMPRead(BLOG_LOCAL_BASE "/2017February/Img000.BMP")) {
    if (dc->width==16 && dc->height==2 && GrPeek(dc,2,1)==RED &&
        GrPeek(dc,1,1)==BLACK)
      mask|=2;
    DCDel(dc);
  }
  p=FileNameNumNext(BLOG_LOCAL_BASE "/2017February/Img*","Img%03d.BMP");
  if (!StrCmp(p,"Img001.BMP"))
    mask|=4;
  Free(p);
  return mask;
}

I64 AccountIndex()
{
  I64 mask=0;
  U8 *file="B:/Index.DD",*data="Title One\nOne\nTitle Two\nTwo\n",*p;
  FileWrite(file,data,StrLen(data));
  YouTubeAdd(file,"Title Three","Three");
  YouTubeAdd(file,"Title Three","Ignore");
  if (p=FileRead(file)) {
    if (!StrCmp(p,"Title One\nOne\nTitle Three\nThree\nTitle Two\nTwo\n"))
      mask|=8;
    Free(p);
  }
  if (p=YouTubeGet(file,"Title Three")) {
    if (!StrCmp(p,"Three"))
      mask|=16;
    Free(p);
  }
  if (!(p=YouTubeGet(file,"Absent")))
    mask|=32;
  Free(p);
  return mask;
}

I64 AccountHtml()
{
  I64 mask=0,n;
  U8 *src="B:/Acct.DD",*dst="B:/Acct.html",*p,
     *data="A < B & C\n$$LK,\"Open\",A=\"FL:::/Demo/Print.HC,4\"$$\nLast line.\n";
  p=URLPercentSpaces("One two three");
  if (!StrCmp(p,"One%20two%20three"))
    mask|=64;
  Free(p);
  p=URLPlusSpaces("One two three");
  if (!StrCmp(p,"One+two+three") && ExtDecFromHex("F06FA23C9",4)==623)
    mask|=128;
  Free(p);
  p=TOSLinkCvt2("T:/Demo/Print.HC.Z",42);
  if (!StrCmp(p,PERSONAL_WEB "/Demo/Print.html#l42"))
    mask|=256;
  Free(p);
  FileWrite(src,data,StrLen(data));
  TOSToHtml(src,dst,"HEADER","BEGIN","END","FOOT");
  if (p=FileRead(dst,&n)) {
    if (n==1120 && StrMatch("HEADER<style",p)==p &&
        StrMatch("BEGIN<a name=\"l1\"></a>",p) &&
        StrMatch("A &lt; B &amp; C",p) &&
        StrMatch("<a href=\"" PERSONAL_WEB "/Demo/Print.html#l4\">",p) &&
        StrMatch("<a name=\"l3\"></a>Last line.\n</span>ENDFOOT",p))
      mask|=512;
    Free(p);
  }
  return mask;
}

I64 AccountTools()
{
  I64 mask=0;
  CDate dt=Str2Date("2/12/2017");
  if (CDate2Unix(dt)-NIST_TIME_OFFSET==1486865664 &&
      Unix2CDate(CDate2Unix(dt))-dt==-39424 &&
      CDate2Unix(Unix2CDate(1486800000))==1486800000)
    mask|=1024;
  if (AccountRAM) {
    mask|=AccountBlog(dt);
    mask|=AccountIndex;
    mask|=AccountHtml;
  }
  return mask;
}

I64 account_mask=AccountTools;
"Account tools %X DONE\n",account_mask;
