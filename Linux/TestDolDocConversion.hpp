#pragma once

static std::string CaptureConvertedDoc(CCharacterGraphicsTest &test,
                                       const std::string &extension)
{
  const auto name="DemoOutPage."+extension;
  test.enter_setup("cvdata=FileRead(\"B:/"+name+"\",&cvsize);");
  test.cmd("\"Converted "+extension+R"( %X %X %X\n",cvdata,&cvsize,&cvdata;)");
  const auto addr=test.addresses("Converted "+extension+" ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,addr[1])[0];
  Check(size && size<=32768 && test.in_memory(addr[0],size),
        "Invalid converted document buffer");
  const auto bytes=CaptureCompilerMemory(test.vm,test.dir/name,addr[0],size);
  test.enter_setup("Free(cvdata);");
  return {bytes.begin(),bytes.end()};
}

static uint64_t ConvertedDocHash(std::string text,std::string_view generator={})
{
  // The original demo inserts the OS name and the age of TempleOS at run time.
  if (!generator.empty()) {
    const auto tag="<meta name=\"generator\" content=\""+std::string(generator)+"\">";
    const auto pos=text.find(tag);
    Check(pos!=text.npos,"Converted HTML has the wrong generator tag");
    text.replace(pos,tag.size(),"<meta name=\"generator\" content=\"OS\">");
  }
  const std::regex age(R"((lines of TempleOS over the last )[0-9]+\.[0-9])");
  Check(std::regex_search(text,age),"Converted page lacks the generated TempleOS age");
  text=std::regex_replace(text,age,"$1AGE");
  uint64_t hash=14695981039346656037ULL;
  for (uint8_t byte:text)
    hash=(hash^byte)*1099511628211ULL;
  return hash;
}

static void VerifyDolDocConversion(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(140s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *cvbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup(R"(cvbd->max_blk=1023;BlkDevAdd(cvbd,,0,1);HomeSet("B:/");)");
  test.enter_setup(R"(Cd("T:/Demo/ToHtmlToTXTDemo");)");
  test.enter_setup("I64 cvsize;U8 *cvdata;");
  test.cmd(test.reference ?
      R"(ExeFile2("TXTGen.HC.Z");"TXT result %d\n",6*7;)" :
      R"(ExeFile2("TXTGen.HC");"TXT result %d\n",6*7;)");
  test.wait_text("TXT result 42");
  const auto plain=CaptureConvertedDoc(test,"TXT");
  Check(ConvertedDocHash(plain)==0x8926A481C86398E8ULL,
        "TXTGen.HC output differs from the pinned TempleOS DVD");

  test.cmd(test.reference ?
      R"(ExeFile2("HtmlGen.HC.Z");"HTML result %d\n",6*7;)" :
      R"(ExeFile2("HtmlGen.HC");"HTML result %d\n",6*7;)");
  test.wait_text("HTML result 42");
  const auto html=CaptureConvertedDoc(test,"html");
  Check(ConvertedDocHash(html,test.reference ? "TempleOS V5.03" : "UnholyOS") ==
        0x5E39B2D2B845673DULL,
        "HtmlGen.HC output differs from the pinned TempleOS DVD");
  std::cout<<"Original DolDoc converters wrote "<<plain.size()<<" text bytes and "
           <<html.size()<<" HTML bytes with anchors and links\n";
}
