#pragma once

static void VerifySupplementalGuest(auto verify)
{
  // Exercise both RedSea and FAT32 FileRead, including archive expansion and
  // a raw file substantially larger than a single disk transfer.
  constexpr const char *paths[]{
      "Sup1Games/Flappy.HC.Z", "Sup1Blog/NumBible.TXT",
      "Sup2Hymns/adopted.HC.Z", "Sup3Hymns/allowed.HC.Z"};
  for (size_t i=0;i<2*std::size(paths);i++) {
    std::string path=paths[i%std::size(paths)],source=path;
    if (source.ends_with(".Z")) source.resize(source.size()-2);
    const auto folder=i<std::size(paths)?path.substr(0,4):"Supplemental";
    verify("Home/"+folder+"/"+path,"Home/Supplemental/"+source,
           "supplemental-"+std::to_string(i)+".bin");
  }
  std::cout<<"Guest read original supplemental payloads from both layouts of all three discs\n";
}
