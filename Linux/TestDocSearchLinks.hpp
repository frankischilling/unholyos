#pragma once

#include "Bootstrap/RedSeaMedia.hpp"
#include <iomanip>

// FF and FA search parsed document entries. A byte search misses text like
// BP="" in DolDocOverview.DD because the file stores the quotes as \".
static std::set<std::string> DocSearchLinks(const fs::path &media)
{
  std::set<std::string> links;
  const auto files=RedSeaMedia::ReadRedSea(FileRead(media),RedSeaMedia::CTree::Distribution);
  for (const auto &[path,packed]:files) {
    const auto name=RedSeaMedia::SourceName(path);
    if (!name.ends_with(".DD") && !name.ends_with(".HC") && !name.ends_with(".HH") &&
        !name.ends_with(".IN") && !name.ends_with(".PRJ"))
      continue;
    const auto data=RedSeaMedia::Expand(path,packed);
    const std::string text(data.begin(),std::find(data.begin(),data.end(),0));
    for (size_t pos=0;(pos=text.find("A=\"",pos))!=text.npos;) {
      pos+=3;
      const auto target=std::string_view(text).substr(pos);
      if (!target.starts_with("FF:::/") && !target.starts_with("FA:::/") &&
          !target.starts_with("PF:::/"))
        continue;
      std::string link;
      for (;pos<text.size() && text[pos]!='"';pos++) {
        if (text[pos]=='\\' && pos+1<text.size() && text[pos+1]=='"')
          pos++;
        link+=text[pos];
      }
      Check(pos<text.size() && link.find_first_of("\r\n$")==link.npos,
            ("Malformed search link in "+path).c_str());
      links.insert(link);
    }
  }
  return links;
}

static void VerifyDocSearchLinks(CCharacterGraphicsTest &test,const fs::path &media)
{
  const auto links=DocSearchLinks(media);
  Check(links.contains("FA:::/Adam/DolDoc/DocPlain.HC,DataTagWidth") &&
        links.contains("FF:::/Doc/DolDocOverview.DD,BP=\"\"") &&
        links.contains("PF:::/Demo/AcctExample/TOS/TOSCfg.HC,TOS_CFG"),
        "Missing anchor, quoted text or plain text search");
  const auto file=test.dir/"DocSearchLinks.HC";
  std::ofstream source(file);
  source<<"U0 CheckDocSearchLinks(){I64 n=0;\n";
  for (const auto &link:links)
    source<<"if(Ed("<<std::quoted(link)<<",EDF_BAIL)) n++;"
            "else \"Missing link %s\\n\","<<std::quoted(link)<<";\n";
  source<<"\"Document searches %d DONE\\n\",n;}\nCheckDocSearchLinks;\n";
  source.close();
  Check(bool(source),"Could not write the DVD search probe");
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(file,true,true,true);
  const auto screen=test.visible(test.wait_text(" DONE",3000));
  const auto result="Document searches "+std::to_string(links.size())+" DONE";
  if (screen.find(result)==screen.npos)
    throw std::runtime_error("A DVD search failed in Ed\n"+screen);
  std::cout<<"Ed found "<<links.size()<<" distinct DVD search and anchor targets\n";
}
