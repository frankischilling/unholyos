#pragma once

#include "Bootstrap/AssemblyLinks.hpp"
#include <iomanip>

static bool DocPathTarget(std::string_view path)
{
  return path.starts_with("::/") || path.starts_with("~/") ||
         path.starts_with("/") || path.starts_with("./") || path.starts_with("../");
}

struct CDocMediaLinks
{
  std::set<std::string> searches,topics,bible,addresses,manuals;
  std::map<std::pair<std::string,std::string>,std::string> files;

  void Add(const std::string &source,const std::string &target)
  {
    if (target.starts_with("MN:")) {
      manuals.insert(target);
      return;
    }
    if (target.starts_with("AD:")) {
      addresses.insert(target);
      return;
    }
    if (target.starts_with("BF:")) {
      bible.insert(target);
      return;
    }
    if (target.starts_with("HI:")) {
      topics.insert(target);
      return;
    }
    if (target.starts_with("FF:::/") || target.starts_with("FA:::/") ||
        target.starts_with("PF:::/")) {
      searches.insert(target);
      return;
    }
    // Keep FI: and plain tags distinct. Relative paths and drive fallbacks
    // depend on the directory of the document containing the link.
    std::string_view path=target;
    if (path.starts_with("FI:") || path.starts_with("FL:") ||
        path.starts_with("FF:") || path.starts_with("FA:") ||
        path.starts_with("PI:") || path.starts_with("PL:") || path.starts_with("PF:"))
      path.remove_prefix(3);
    else if (!DocPathTarget(path))
      return;
    const bool relative=path.starts_with("./") || path.starts_with("../");
    const bool drive=path.size()>1 && path[1]==':' && path[0]!=':';
    const auto dir=relative || drive ?
        fs::path(source).parent_path().generic_string() : "";
    files.try_emplace(std::pair{target,dir},source);
  }
};

// FF and FA search parsed document entries. A byte search misses text like
// BP="" in DolDocOverview.DD because the file stores the quotes as \".
static CDocMediaLinks DocSearchLinks(const RedSeaMedia::CFiles &files)
{
  CDocMediaLinks links;
  const std::regex tag(R"lk(\$LK[^,$\r\n]*,"([^"$\r\n]+)"\$)lk");
  for (const auto &[path,packed]:files) {
    const auto name=RedSeaMedia::SourceName(path);
    if (!name.ends_with(".DD") && !name.ends_with(".HC") && !name.ends_with(".HH") &&
        !name.ends_with(".IN") && !name.ends_with(".PRJ") && !name.ends_with(".UCPP") &&
        !name.ends_with(".UHPP") && !name.ends_with(".asm") && !name.ends_with(".inc"))
      continue;
    const auto data=RedSeaMedia::Expand(path,packed);
    const std::string text(data.begin(),std::find(data.begin(),data.end(),0));
    // A program can print a link with the quotes escaped inside a
    // literal. Leave computed names and format fields to the program.
    for (size_t pos=0;(pos=text.find("A=\\\"",pos))!=text.npos;) {
      pos+=4;
      if (pos+3>text.size() || (text[pos+2]!=':' &&
          !DocPathTarget(std::string_view(text).substr(pos))))
        continue;
      const auto end=text.find_first_of("%\\\"\r\n$",pos);
      if (end!=text.npos && text.compare(end,2,"\\\"")==0)
        links.Add(path,text.substr(pos,end-pos));
    }
    if (text.find("$LK")!=text.npos)
      for (std::sregex_iterator it(text.begin(),text.end(),tag),end;it!=end;++it)
        links.Add(path,(*it)[1].str());
    for (size_t pos=0;(pos=text.find("A=\"",pos))!=text.npos;) {
      pos+=3;
      const auto target=std::string_view(text).substr(pos);
      if (!DocPathTarget(target) && (target.size()<3 || target[2]!=':' ||
          (target[0]!='F' && target[0]!='P' && !target.starts_with("HI:") &&
           !target.starts_with("BF:") && !target.starts_with("AD:") &&
           !target.starts_with("MN:"))))
        continue;
      std::string link;
      for (;pos<text.size() && text[pos]!='"';pos++) {
        if (text[pos]=='\\' && pos+1<text.size() && text[pos+1]=='"')
          pos++;
        link+=text[pos];
      }
      Check(pos<text.size() && link.find_first_of("\r\n$")==link.npos,
            ("Malformed search link in "+path).c_str());
      if (!DocPathTarget(link) || link.find('%')==link.npos)
        links.Add(path,link);
    }
  }
  return links;
}

static void VerifyHelpTopics(CCharacterGraphicsTest &test,const CDocMediaLinks &links)
{
  const std::map<std::string,std::string> aliases{
      {"HI:Circular Queue","Data Types/Circular Queue"},
      {"HI:Doc","DolDoc"},{"HI:Math/CMathODE","Math/ODE"}};
  Check(links.topics.size()>=58 && links.topics.contains("HI:Profiler") &&
        links.topics.contains("HI:Keyboard Devices/System"),"Missing DVD help links");
  const auto file=test.dir/"DocHelpTopics.HC";
  std::ofstream source(file);
  source<<ReadText("Linux/Fixtures/HelpTopicsProbe.HC")<<'\n';
  for (const auto &link:links.topics) {
    source<<"TopicLink("<<std::quoted(link);
    if (const auto it=aliases.find(link);it!=aliases.end())
      source<<','<<std::quoted(it->second);
    source<<");\n";
  }
  source<<R"("Help topics %d %d %d %d DONE\n",media_topics,media_public,media_aliases,media_sites;
)";
  source.close();
  Check(bool(source),"Could not write the help topic probe");
  test.vm.ResetDeadline(120s);
  test.upload(file,true,true,true);
  const std::regex report(R"(Help topics (\d+) (\d+) (\d+) (\d+) DONE)");
  const auto screen=test.visible(test.wait([&](const auto &cells) {
    return std::regex_search(CCharacterGraphicsTest::visible(cells),report);
  },"Missing DVD help topic report",3000));
  std::smatch m;
  if (!std::regex_search(screen,m,report) || std::stoul(m[1])!=links.topics.size() ||
      std::stoul(m[2])<1800 || std::stoul(m[3])!=aliases.size() || std::stoul(m[4])<74)
    throw std::runtime_error("Incomplete DVD help topics\n"+screen);
  std::cout<<"Verified "<<m[1]<<" help topics, "<<m[2]<<" public entries and "
           <<m[4]<<" source links from "<<m[3]<<" older topic names\n";
}

// BibleLinks.TXT records EdLinkCvt and DocFind on Terry A. Davis's 5.03
// DVD. A range searches for the first verse. Seven start inside a line.
static void VerifyBibleLinks(CCharacterGraphicsTest &test,const CDocMediaLinks &links)
{
  const auto file=test.dir/"DocBibleLinks.HC";
  std::ofstream source(file);
  source<<R"(I64 bible_hits=0;
CDoc *bible_doc=DocRead(BIBLE_FILENAME,DOCF_PLAIN_TEXT|DOCF_NO_CURSOR);
U0 BibleTarget(U8 *link,I64 book,U8 *verse,I64 row,I64 col)
{
  U8 *name=NULL,*needle=NULL;
  I64 line=0;
  if (EdLinkCvt(link,&name,&needle,&line,EDF_BAIL)==LK_BIBLE_FIND &&
      name && name[0]==blkdev.boot_drv_let && !StrCmp(name+2,"/Misc/Bible.TXT.Z") &&
      line==book && needle && !StrCmp(needle,verse) &&
      DocFind(bible_doc,line,needle) && bible_doc->cur_entry->y+1==row &&
      bible_doc->cur_col==col)
    bible_hits++;
  else "Wrong verse for %s\n",link;
  Free(name);
  Free(needle);
}
)";
  std::ifstream expected("Linux/Fixtures/BibleLinks.TXT");
  std::string line;
  for (const auto &link:links.bible) {
    Check(bool(std::getline(expected,line)),"Missing reference Bible link");
    std::istringstream fields(line);
    std::string name,verse;
    int book=0,row=0,col=0;
    Check(std::getline(fields,name,'\t') && name==link &&
          fields>>book>>verse>>row>>col && fields.eof() && book>0 && row>=book && col>=0,
          ("Unexpected Bible link "+link).c_str());
    source<<"BibleTarget("<<std::quoted(link)<<','<<book<<','<<std::quoted(verse)
          <<','<<row<<','<<col<<");\n";
  }
  Check(links.bible.size()==97 && !std::getline(expected,line),"Incomplete Bible link set");
  source<<"DocDel(bible_doc);\n\"Bible targets %d DONE\\n\",bible_hits;\n";
  source.close();
  Check(bool(source),"Could not write the Bible link probe");
  test.vm.ResetDeadline(180s);
  test.upload(file,true,true,true);
  test.wait_text("Bible targets "+std::to_string(links.bible.size())+" DONE",6000);
  std::cout<<"DocFind matched "<<links.bible.size()<<" Bible lines and columns\n";
}

static void VerifyManualLinks(CCharacterGraphicsTest &test,const CDocMediaLinks &links,
                              unsigned part=0)
{
  Check(links.manuals.size()>=690 && links.manuals.contains("MN:BootMHDZero") &&
        links.files.contains({"FI:::/Doc/SpriteSideBar.DD.Z",""}) &&
        links.files.contains({"FI:::/Adam/God/HSNotes.DD",""}) &&
        links.searches.contains("FF:::/Adam/DolDoc/DocInit.HC,ST_DOC_FLAGS") &&
        links.searches.contains("FF:::/PersonalMenu.DD.Z,X-Caliber"),
        "Missing program link targets");
  const auto file=test.dir/"DocManuals.HC";
  std::ofstream out(file);
  out<<R"(I64 media_manuals=0;
U0 ManualAt(U8 *link)
{
  U8 *file=NULL;
  I64 row=0;
  if (EdLinkCvt(link,&file,,&row,EDF_BAIL)==LK_FILE_LINE && row>0 &&
      file && FileFind(file,,FUF_JUST_FILES|FUF_Z_OR_NOT_Z|FUF_SCAN_PARENTS) &&
      Ed(link,EDF_BAIL))
    media_manuals++;
  else
    "Missing %s at %s,%d\n",link,file,row;
  Free(file);
}
)";
  // Alternate names from the sorted set to spread large sources across both boots.
  size_t i=0;
  for (const auto &manual:links.manuals) {
    if (!part || i%2+1==part)
      out<<"ManualAt("<<std::quoted(manual)<<");\n";
    i++;
  }
  const auto count=part?(links.manuals.size()+2-part)/2:links.manuals.size();
  out<<R"("Media manuals %d DONE\n",media_manuals;
)";
  out.close();
  Check(bool(out),"Could not write the manual link probe");
  test.vm.ResetDeadline(180s);
  test.upload(file,true,true,true);
  test.wait_text("Media manuals "+std::to_string(count)+" DONE",6000);
  std::cout<<"Ed opened "<<count<<" DVD manual destinations\n";
}

static void VerifyFileLinks(CCharacterGraphicsTest &test,const CDocMediaLinks &links,
                            unsigned part=0)
{
  // DocLinkChk accepts any line in an existing file. Use Ed with EDF_BAIL
  // to check DocGoToLine on the parsed document as well.
  const auto file=test.dir/"DocFiles.HC";
  std::ofstream out(file);
  out<<R"(CDoc *media_doc=DocNew("::/Doc/Print.DD");
I64 media_hits=0,media_lines=0;
U0 LinkAt(U8 *link,Bool numbered)
{
  U8 *path=FileNameAbs(media_doc->filename.name);
  CDirContext *dirc;
  Bool valid=DocLinkChk(media_doc,link);

  dirc=DirContextNew(path);
  Free(path);
  if (valid && Ed(link,EDF_BAIL)) {
    media_hits++;
    if (numbered)
      media_lines++;
  } else
    "Missing %s in %s\n",link,media_doc->filename.name;
  DirContextDel(dirc);
}
)";
  // RegDft creates the file only on a writable drive. Check the same
  // unresolved Home path returned by the stock DVD.
  Check(links.files.contains({"~/Registry.HC",""}) &&
        links.files.contains({"FI:~/Registry.HC",""}) &&
        links.files.contains({"FI:./Camp.HC","Home/Supplemental/Sup1Games/AfterEgypt"}) &&
        links.files.contains({"~/Sup1/Sup1Games/Rocks.HC",""}) &&
        links.files.contains({"::/Doc/TimeDate.DD",""}) &&
        links.files.contains({"FL:::/Adam/Gr/SpriteEd.HC,789",""}),
        "Missing Home, relative or line link");
  // The first guest checks both registry spellings. The second
  // follows native links after its share of the editor checks.
  const size_t registry=part==2?0:2;
  if (registry)
    out<<R"(U8 *reg_target=DocLinkFile("FI:~/Registry.HC");
if (reg_target && *reg_target==blkdev.boot_drv_let &&
    !StrCmp(reg_target+1,":/Home/Registry.HC") &&
    !DocLinkChk(media_doc,"FI:~/Registry.HC") &&
    !DocLinkChk(media_doc,"~/Registry.HC")) media_hits+=2;
Free(reg_target);
)";
  std::map<std::string,std::vector<std::string>> by_source;
  std::set<std::string> lines;
  size_t index=0,opened=0;
  for (const auto &[key,src]:links.files) {
    if (key.first=="~/Registry.HC" || key.first=="FI:~/Registry.HC")
      continue;
    const auto owner=index++%2+1;
    if (!part || part==owner) {
      by_source[src].push_back(key.first);
      opened++;
    }
    if (key.first.starts_with("FL:::/") || key.first.starts_with("FL:/") ||
        key.first.starts_with("PL:::/") || key.first.starts_with("PL:/"))
      lines.insert(key.first);
  }
  Check(index+2==links.files.size() &&
        lines.contains("FL:/StartOS.HC,1") && lines.contains("FL:::/Adam/Gr/SpriteEd.HC,789"),
        "Missing numbered links to installed and archived sources");
  size_t numbered=0;
  for (const auto &[src,targets]:by_source) {
    out<<"StrCpy(media_doc->filename.name,"<<std::quoted("::/"+src)<<");\n";
    for (const auto &target:targets) {
      const bool line=lines.contains(target);
      numbered+=line;
      out<<"LinkAt("<<std::quoted(target)<<","<<line<<");\n";
    }
  }
  Check(opened==(part?(index+2-part)/2:index),"Incomplete file link partition");
  out<<R"(DocDel(media_doc);
"Media links %d lines %d DONE\n",media_hits,media_lines;
)";
  out.close();
  Check(bool(out),"Could not write the media link probe");
  test.vm.ResetDeadline(180s);
  test.upload(file,true,true,true);
  // The title bar can show part of the format string during compilation.
  // Wait for the rendered count and terminator from this probe.
  test.wait_text("Media links "+std::to_string(opened+registry)+" lines "+
                 std::to_string(numbered)+" DONE",6000);
  std::cout<<"Ed opened "<<opened<<" DVD file links, including "
           <<numbered<<" numbered links\n";
  std::cout<<"DocLinkChk checked "<<opened+registry<<" DVD file links\n";
  if (part==1)
    return;
  // EdLinkCvt executes AD expressions. Keep the literal in the fixture
  // and require a separate check for any new address on the DVD.
  Check(links.addresses==std::set<std::string>{"AD:0x11000"},"Unexpected DVD address links");
  test.upload(fs::absolute("Linux/Fixtures/DocNativeLinks.HC"),true,true,true);
  // The last row ends the probe even if an earlier mask differs.
  const auto report=test.visible(test.wait([&](const auto &cells) {
    const auto text=test.visible(cells);
    const auto last=text.rfind("Native source text ");
    return last!=text.npos && text.find(" DONE",last)<text.find('\n',last);
  },"Native source checks did not finish",3000));
  for (const char *row:{"Native link rows 7FFF DONE","External rows 3F DONE",
                        "Kernel label rows FF DONE","Training rows 7 DONE",
                        "God entry rows F DONE","Layout rows 1FF DONE",
                        "Heap class rows 1 DONE","Native source text 3FF DONE"})
    if (report.find(row)==report.npos)
      throw std::runtime_error(std::string("Missing ")+row+"\n"+report);
  std::cout<<"Verified native bodies, ABI adapters, live HolyC definitions, macros, AD:0x11000, DskPrt and TextDemo\n";
}

static void VerifyRegistryLinks(CCharacterGraphicsTest &test)
{
  // On the hard disk RegDft has already saved the live Home registry.
  test.cmd(R"(CDoc *reg_doc=DocNew("::/Doc/Print.DD");)");
  test.cmd(R"(U8 *reg_target=DocLinkFile("FI:~/Registry.HC");)");
  test.cmd(R"("Registry source %s %d %d\n",reg_target+1,DocLinkChk(reg_doc,"FI:~/Registry.HC"),DocLinkChk(reg_doc,"~/Registry.HC");)");
  test.wait_text("Registry source :/Home/Registry.HC.Z 1 1");
  test.cmd(R"("Registry editor %d %d\n",Ed("FI:~/Registry.HC",EDF_BAIL),Ed("~/Registry.HC",EDF_BAIL);)");
  test.wait_text("Registry editor 1 1");
  test.cmd("DocDel(reg_doc);Free(reg_target);");
  std::cout<<"Both registry links opened the installed Home file\n";
}

static void VerifySearchTargets(CCharacterGraphicsTest &test,const RedSeaMedia::CFiles &files,
                                const CDocMediaLinks &media_links)
{
  const auto &links=media_links.searches;
  const CAssemblyLinks assembly(files);
  Check(links.contains("FA:::/Adam/DolDoc/DocPlain.HC,DataTagWidth") &&
        links.contains("FF:::/Doc/DolDocOverview.DD,BP=\"\"") &&
        links.contains("PF:::/Demo/AcctExample/TOS/TOSCfg.HC,TOS_CFG"),
        "Missing anchor, quoted text or plain text search");
  const auto file=test.dir/"DocSearchLinks.HC";
  std::ofstream source(file);
  source<<R"(Bool CheckAsmLink(U8 *link,U8 *path,I64 line)
{
  U8 *p=NULL;
  I64 row=0;
  EdLinkCvt(link,&p,,&row);
  if (p && *p==blkdev.boot_drv_let && !StrCmp(p+1,path) && row==line) {
    Free(p);
    return TRUE;
  }
  "Wrong assembly link %s -> %s,%d\n",link,p,row;
  Free(p);
  return FALSE;
}
U0 CheckDocSearchLinks(){
  I64 n=0,a=0;
)";
  for (const auto &[name,site]:assembly.sites)
    source<<"a+=CheckAsmLink("<<std::quoted("MN:"+name)<<","<<std::quoted(":/"+site.file)
          <<","<<site.line<<");\n";
  for (const auto &link:links)
    source<<"if(Ed("<<std::quoted(link)<<",EDF_BAIL)) n++;"
            "else \"Missing link %s\\n\","<<std::quoted(link)<<";\n";
  source<<"\"Document searches %d assembly links %d DONE\\n\",n,a;}\nCheckDocSearchLinks;\n";
  source.close();
  Check(bool(source),"Could not write the DVD search probe");
  test.vm.ResetDeadline(180s);
  test.upload(file,true,true,true);
  const auto result="Document searches "+std::to_string(links.size())+
                    " assembly links "+std::to_string(assembly.sites.size())+" DONE";
  test.wait_text(result,3000);
  std::cout<<"Ed found "<<links.size()<<" distinct DVD search and anchor targets\n";
  std::cout<<"EdLinkCvt matched "<<assembly.sites.size()<<" assembly files and lines\n";
}

static void VerifyDocSearchLinks(CCharacterGraphicsTest &test,const fs::path &media,std::string_view mode)
{
  const auto files=RedSeaMedia::ReadRedSea(FileRead(media),RedSeaMedia::CTree::Distribution);
  const auto links=DocSearchLinks(files);
  const bool full=mode=="--doldoc-help";
  test.cmd("WinMax;AutoComplete(0);");
  if (full || mode=="--doldoc-search")
    VerifySearchTargets(test,files,links);
  if (full || mode=="--doldoc-manuals")
    VerifyManualLinks(test,links);
  else if (mode=="--doldoc-manuals-1" || mode=="--doldoc-manuals-2")
    VerifyManualLinks(test,links,mode.back()-'0');
  if (full || mode=="--doldoc-files")
    VerifyFileLinks(test,links);
  else if (mode=="--doldoc-files-1" || mode=="--doldoc-files-2")
    VerifyFileLinks(test,links,mode.back()-'0');
  if (full || mode=="--doldoc-search") {
    VerifyHelpTopics(test,links);
    VerifyBibleLinks(test,links);
  }
}
