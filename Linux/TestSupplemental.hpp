#pragma once

static void VerifySupplementalGuest(CCharacterGraphicsTest &test)
{
  // Exercise both RedSea and FAT32 FileRead, including archive expansion and
  // a raw file substantially larger than a single disk transfer.
  constexpr const char *paths[]{
      "Sup1Games/Flappy.HC.Z", "Sup1Blog/NumBible.TXT",
      "Sup2Hymns/adopted.HC.Z", "Sup3Hymns/allowed.HC.Z"};
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;DocClear(,1);");
  test.cmd("I64 suppl_len;U8 *suppl_data;");
  for (size_t i=0;i<2*std::size(paths);i++) {
    std::string path=paths[i%std::size(paths)],source=path;
    if (source.ends_with(".Z")) source.resize(source.size()-2);
    auto expected=FileRead("Home/Supplemental/"+source);
    const auto marker="SUPMEDIA"+std::to_string(i)+" ";
    // Print the addresses in the same command as the read. Large reads
    // can occupy the task after the next keystrokes have arrived.
    const auto folder=i<std::size(paths)?path.substr(0,4):"Supplemental";
    const auto guest="::/Home/"+folder+"/"+path;
    test.cmd((i?std::string("Free(suppl_data);"):std::string{})+
             "suppl_data=FileRead(\""+guest+"\",&suppl_len);\""+
             marker+R"(%X %X %X\n",suppl_data,&suppl_len,&suppl_data;)");
    const auto fields=test.addresses(marker,{1,8,8},600);
    const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(size==expected.size() && test.in_memory(fields[0],size),
          ("Supplemental file length differs: "+guest).c_str());
    const auto captured=CaptureGuestFile(test.vm,test.dir/("supplemental-"+std::to_string(i)+".bin"),
                                         fields[0],size);
    Check(FileRead(captured)==expected,("Guest supplemental payload differs: "+guest).c_str());
  }
  test.cmd("Free(suppl_data);");
  std::cout<<"Guest read original supplemental payloads from both layouts of all three discs\n";
}
