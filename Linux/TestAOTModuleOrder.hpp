#pragma once

static void VerifyAOTModuleOrder(CCharacterGraphicsTest &test)
{
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *ordbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("ordbd->max_blk=511;BlkDevAdd(ordbd,,0,1);Drv('B');");
  test.enter_setup(R"(U8 *ordsrc="U8 *b=\"b\",*a=\"a\";\n";)");
  test.enter_setup(R"(FileWrite("ORD.HC",ordsrc,StrLen(ordsrc));)");
  test.enter_setup(R"("Order compile %d\n",Cmp("ORD.HC",,"ORD.BIN");)");
  test.wait_text("Order compile 0");
  test.enter_setup(R"(I64 ordsize;U8 *ordbin=FileRead("ORD.BIN",&ordsize);)");
  test.enter_setup(R"("ORDER %X %X %X\n",ordbin,&ordsize,&ordbin;)");
  const auto fields=test.addresses("ORDER ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
  Check(size==96 && test.in_memory(fields[0],size),"Unexpected ORD.BIN size");
  const auto path=test.dir/"ORD.BIN";
  test.vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                  std::to_string(fields[0])+R"(,"size":)"+std::to_string(size)+
                  R"(,"filename":")"+path.string()+R"("}})");
  const auto bytes=FileRead(path);
  // CBinFile, two pointer slots and strings, absolute sites, then exports.
  constexpr uint8_t expected[96]={
    0xEB,0x1E,0,0,'T','O','S','B',
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x7F,
    58,0,0,0,0,0,0,0, 96,0,0,0,0,0,0,0,
    8,0,0,0,0,0,0,0, 'b',0,0,0,0,0,0,0,
    24,0,0,0,0,0,0,0, 'a',0,
    20,2,0,0,0,0, 16,0,0,0, 0,0,0,0,
    16,16,0,0,0,'a',0, 16,0,0,0,0,'b',0
  };
  Check(std::equal(bytes.begin(),bytes.end(),std::begin(expected),std::end(expected)),
        "ORD.BIN differs from the pinned module layout");
  test.enter_setup(R"(Load("ORD.BIN");)");
  test.enter_setup(R"(CHash *ordb=HashFind("b",Fs->hash_table,HTT_EXPORT_SYS_SYM);)");
  test.enter_setup(R"("Order value %s\n",*HashVal(ordb)(U8 **);)");
  test.wait_text("Order value b");
  std::cout<<"AOT module header, payload, and patch table matched TempleOS\n";
}
