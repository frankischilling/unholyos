#pragma once

#include "ReferenceProjects.hpp"

// From Terry A. Davis's TempleOS V5.03 DVD. The Linux files are downloads.
// Never run a program from the image to check its contents.
static void VerifyDownloads(const CFiles &dvd)
{
  static constexpr struct {
    const char *path;
    size_t size;
    uint64_t hash;
  } originals[]{
    {"Downloads/Linux/TOSZ",29280,0x9c5b06ba6a84d27dULL},
    {"Downloads/Linux/TOSZ.CPP",27948,0x676e3ea76ef43608ULL},
    {"Downloads/Linux/gw",154,0x67c206985223c22bULL},
    {"Downloads/Linux/make_tosz",75,0xca54be2ac4cc64adULL},
    {"Downloads/ReadMe.TXT",1101,0xbc334d0f67ee4141ULL},
    {"Downloads/TemplarLetters/TSheikhs/171207SerialPort.DD.Z",855,0xb999ec1292e26738ULL},
    {"Doc/Boot.DD.Z",5433,0x42091aebaa7b7c30ULL},
  };
  for (const auto &[name,size,hash]:originals) {
    const auto data=Expand(name,FindFile(dvd,name));
    Require(data.size()==size && DistributionHash(data)==hash,
            std::string("V5.03 file changed: ")+name);
  }
  for (const std::string name:{"UnholyBoot","UnholyPC","UnholyGuide"}) {
    const auto file="Doc/"+name+".DD";
    Require(DistributionBytes(dvd,file)==FileRead(file),"Wrong UnholyOS guide: "+file);
  }
  std::cout<<"Verified six Downloads files, the original boot article and three UnholyOS guides\n";
}

static bool HasDistributionFile(const CFiles &files,const std::string &name)
{
  return files.contains(name) || files.contains(name+".Z");
}

// Count correspondences separately from installed files. An original
// HolyC program can have a path here without a native implementation.
static void VerifyReferenceLayout(const fs::path &root,const std::set<std::string> &paths)
{
  const std::set<std::string> elsewhere{
    "0000Boot/0000Kernel.BIN.C","Compiler/Compiler.BIN","Compiler/Compiler.MAP",
    "Kernel/Kernel.MAP","Compiler/Compiler.PRJ","Kernel/Kernel.PRJ","ReadMe.TXT",
    "Linux/GodPassage","Linux/GodWords","Linux/GodWords100","Linux/TOSZ",
    "Linux/gw","Linux/make_tosz","Downloads/Linux/TOSZ","Downloads/Linux/gw",
    "Downloads/Linux/make_tosz"};
  auto exceptions=elsewhere;
  for (auto [old_name,project,name]:ReferenceProjects::variants) {
    const auto data=FileRead(root/project);
    const std::string source(data.begin(),data.end());
    const auto native=fs::path(project).parent_path()/(std::string(name)+".UCPP");
    Require(source.find(std::string("#include \"")+name+"\"")!=source.npos &&
            fs::is_regular_file(native),"Missing active translation: "+native.string());
    exceptions.insert(old_name);
  }
  size_t mapped=0;
  for (const auto &file:paths) {
    if (exceptions.erase(file))
      continue;
    bool found=fs::is_regular_file(file);
    if (!found && (file.ends_with(".HC") || file.ends_with(".HH")))
      for (const auto *ext:{".UCPP",".UHPP",".asm",".mk"})
        if (fs::is_regular_file(fs::path(file).replace_extension(ext))) {
          found=true;
          break;
        }
    Require(found,"Missing reference path: "+file);
    mapped++;
  }
  Require(exceptions.empty() && mapped==665,"Unexpected source layout");
  std::cout<<mapped<<" corresponding paths, "<<std::size(ReferenceProjects::variants)<<" older names, "
           <<elsewhere.size()<<" host, project and generated files\n";
}

// Four installed documents add links or describe native files. Compare
// everything around those edits, including the binary tail of HelpIndex.DD.
static void VerifyDocumentEdit(const std::string &name,const Bytes &pinned,const Bytes &installed)
{
  std::string text(installed.begin(),installed.end());
  if (name=="Doc/ChgLog.DD") {
    const std::string current="FF:::/Doc/Source/TempleOS-5.02/TOSMisc.HC,public I64 Profanity(";
    const auto pos=text.find(current);
    Require(pos!=text.npos,"Missing historical source link");
    text.replace(pos,current.size(),"FF:::/Demo/AcctExample/TOS/TOSMisc.HC,Profanity");
  } else if (name=="Doc/Requirements.DD") {
    constexpr std::string_view note=
        R"(For this build, see $LK,"UnholyOS requirements",A="FI:::/Doc/UnholyPC.DD"$. Terry A. Davis wrote the following guide for TempleOS.)" "\n\n";
    const auto pos=text.find(note);
    Require(pos!=text.npos && pos==text.find("\n\n")+2,"Missing link to UnholyOS requirements");
    text.erase(pos,note.size());
  } else {
    const bool help=name=="Doc/HelpIndex.DD";
    if (help) {
      constexpr std::string_view label=R"($LK,"TempleOS requirements",A="FI:::/Doc/Requirements.DD"$)";
      const auto pos=text.find(label);
      Require(pos!=text.npos,"Missing TempleOS requirements link");
      text.replace(pos,label.size(),R"($LK,"Requirements",A="FI:::/Doc/Requirements.DD"$)");
      Require(text.find(R"($LK,"UnholyOS requirements",A="FI:::/Doc/UnholyPC.DD"$)")!=text.npos,
              "Missing UnholyOS requirements link");
    }
    const auto start=text.find(help ? "$LK,\"About UnholyOS\"" : "$FG,5$Counting source lines$FG$");
    Require(start!=text.npos && (!start || text[start-1]=='\n'),"Missing addition to "+name);
    auto end=start;
    for (int i=0;i<(help?1:8);i++) {
      end=text.find('\n',end);
      Require(end!=text.npos,"Truncated addition to "+name);
      end++;
    }
    text.erase(start,end-start);
  }
  Require(Bytes(text.begin(),text.end())==pinned,"Changed reference text or attachment: "+name);
}

// The editable header follows the build. Doc/Source keeps the pinned file.
static void VerifyProjectHeader(const Bytes &installed,const Bytes &pinned)
{
  std::string expected(pinned.begin(),pinned.end());
#ifdef UNHOLYOS_HEAP_DEBUG
  constexpr std::string_view setting="\n#define _CFG_HEAP_DBG FALSE\n";
  const auto pos=expected.find(setting);
  Require(pos!=expected.npos && expected.find(setting,pos+1)==expected.npos,
          "Missing or duplicated reference heap setting");
  expected.replace(pos,setting.size(),"\n#define _CFG_HEAP_DBG TRUE\n");
#endif
  Require(installed==Bytes(expected.begin(),expected.end()),"Wrong project source: Kernel/KernelA.HH");
}

static void VerifyReferenceFiles(const CFiles &dvd,const fs::path &root,const CFiles &stock)
{
  VerifyDownloads(dvd);
  const std::set<std::string> host{
    "ReadMe.TXT","Linux/GodPassage","Linux/GodWords","Linux/GodWords100",
    "Linux/TOSZ","Linux/TOSZ.CPP","Linux/gw","Linux/make_tosz"};
  const std::set<std::string> generated{
    "0000Boot/0000Kernel.BIN.C","Compiler/Compiler.BIN","Compiler/Compiler.MAP","Kernel/Kernel.MAP"};
  const std::set<std::string> edited{
    "Doc/ChgLog.DD","Doc/FileUtils.DD","Doc/HelpIndex.DD","Doc/Requirements.DD"};

  std::set<std::string> paths;
  for (fs::recursive_directory_iterator i(root),end;i!=end;++i) {
    if (i->path().filename()==".git") {
      i.disable_recursion_pending();
      continue;
    }
    if (i->is_regular_file())
      paths.insert(i->path().lexically_relative(root).generic_string());
  }
  const size_t git_files=paths.size();
  VerifyReferenceLayout(root,paths);
  for (const auto &[name,bytes]:stock)
    paths.insert(name.ends_with(".Z")?name.substr(0,name.size()-2):name);

  const std::set<std::string> startup{"StartOS.HC","PersonalMenu.DD"};
  size_t from_git=0,from_disc=0,archived=0,tools=0,built=0,changes=0;
  size_t configured=0;
  for (const auto &name:paths) {
    if (host.contains(name)) {
      Require(!HasDistributionFile(stock,name),"Unexpected DVD download: "+name);
      tools++;
      continue;
    }
    if (generated.contains(name)) {
      Require(!DistributionBytes(dvd,name).empty(),"Empty native output: "+name);
      built++;
      continue;
    }
    const bool tracked=fs::is_regular_file(root/name);
    const auto pinned=tracked ? FileRead(root/name) : Bytes{};
    // The startup menu is local. Its original is installed with the sources.
    const bool archive=name=="PersonalMenu.DD" || !HasDistributionFile(dvd,name);
    Require(archive==startup.contains(name),"Unexpected project or archive path: "+name);
    const auto installed=DistributionBytes(dvd,archive?"Doc/Source/"+name:name);
#ifdef UNHOLYOS_HEAP_DEBUG
    if (name=="Kernel/KernelA.HH") {
      VerifyProjectHeader(installed,pinned);
      Require(DistributionBytes(dvd,"Doc/Source/"+name)==pinned,"Modified archived kernel header");
      configured++;
      continue;
    }
#endif
    if (edited.contains(name)) {
      VerifyDocumentEdit(name,pinned,installed);
      changes++;
      continue;
    }
    if (tracked && installed==pinned)
      from_git++;
    else {
      Require(HasDistributionFile(stock,name) && installed==DistributionBytes(stock,name),
              "File differs from both reference copies: "+name);
      from_disc++;
    }
    archived+=archive;
  }
  Require(git_files==686 && stock.size()==652 && paths.size()==687 &&
          tools==host.size() && built==generated.size() && changes==edited.size() &&
          from_git+configured==616 && from_disc==55 && archived==startup.size(),
          "Expected the pinned c26482bb archive and TempleOS V5.03 DVD");
  if (configured)
    std::cout<<"Verified the heap debug setting and archived kernel header\n";
  std::cout<<"Compared "<<git_files<<" pinned paths and "<<stock.size()<<" V5.03 paths\n"
           <<from_git<<" pinned and "<<from_disc<<" DVD files match, including "<<archived
           <<" archived sources\n"<<changes<<" edited documents, "<<built<<" build products, "
           <<tools<<" host-only paths\n";
}
