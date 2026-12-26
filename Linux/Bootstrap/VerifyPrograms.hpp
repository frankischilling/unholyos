#pragma once

#include <charconv>

// Terry A. Davis's Apps and Demo trees at c26482bb. A few files use
// the V5.03 DVD bytes, including binary data following the text.
static Bytes DistributionBytes(const CFiles &disc,const std::string &name)
{
  auto packed=disc.find(name+".Z");
  if (packed==disc.end())
    return FindFile(disc,name);
  Require(!disc.contains(name),"Duplicate file on disc: "+name);
  return Expand(packed->first,packed->second);
}

// Include DolDoc attachments and final zeroes after the text.
static uint64_t DistributionHash(const Bytes &bytes)
{
  uint64_t hash=14695981039346656037ULL;
  for (uint8_t b:bytes)
    hash=(hash^b)*1099511628211ULL;
  return hash;
}

static void VerifyPrograms(const CFiles &dvd,const fs::path &reference={},
                           const CFiles *stock=nullptr)
{
  std::ifstream files("Linux/Fixtures/ProgramFiles.LST");
  Require(bool(files),"Missing program inventory");
  size_t apps=0,demos=0,from_dvd=0;
  std::string row,last;
  while (std::getline(files,row)) {
    if (row.ends_with('\r'))
      row.pop_back();
    Require(row.size()>21 && row[16]==' ' && row[20]==' ',"Malformed program record: "+row);
    uint64_t expected;
    const auto end=row.data()+16;
    auto [p,err]=std::from_chars(row.data(),end,expected,16);
    const auto origin=row.substr(17,3),name=row.substr(21);
    Require(err==std::errc{} && p==end && (origin=="Git" || origin=="DVD") &&
            (name.starts_with("Apps/") || name.starts_with("Demo/")) &&
            name.find("..")==name.npos && name.find('\\')==name.npos && last<name,
            "Invalid program record or sort order: "+row);
    last=name;
    apps+=name.starts_with("Apps/");
    demos+=name.starts_with("Demo/");
    from_dvd+=origin=="DVD";

    const auto installed=DistributionBytes(dvd,name);
    Require(DistributionHash(installed)==expected,"Installed program differs: "+name);
    if (stock) {
      const auto pinned=FileRead(reference/name);
      if (origin=="Git")
        Require(installed==pinned,"Program differs from the pinned tree: "+name);
      else
        Require(installed!=pinned && installed==DistributionBytes(*stock,name),
                "Program does not match its DVD source: "+name);
    }
  }
  Require(files.eof() && apps==73 && demos==224 && from_dvd==50,
          "Incomplete Apps or Demo inventory");
  std::cout<<"Verified "<<apps<<" Apps and "<<demos<<" Demo files";
  if (stock)
    std::cout<<" against the pinned sources and V5.03 DVD";
  std::cout<<'\n';
}
