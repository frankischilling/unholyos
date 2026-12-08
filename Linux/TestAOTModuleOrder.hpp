#pragma once

static void VerifyAOTModuleOrder(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *ordbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("ordbd->max_blk=511;BlkDevAdd(ordbd,,0,1);Drv('B');");
  test.enter_setup("I64 ordsize;U8 *ordbin;");
  auto read=[&](const char *name,const char *tag,size_t expected_size) {
    test.enter_setup(std::string("ordbin=FileRead(\"")+name+"\",&ordsize);");
    test.enter_setup(std::string("\"")+tag+R"(%X %X %X\n",ordbin,&ordsize,&ordbin;)");
    const auto fields=test.addresses(tag,{1,8,8});
    const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
    Check(size==expected_size && test.in_memory(fields[0],size),
          (std::string("Unexpected size of ")+name).c_str());
    const auto path=test.dir/name;
    test.vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                    std::to_string(fields[0])+R"(,"size":)"+std::to_string(size)+
                    R"(,"filename":")"+path.string()+R"("}})");
    test.enter_setup("Free(ordbin);");
    return FileRead(path);
  };
  test.enter_setup(R"(U8 *ordsrc="U8 *b=\"b\",*a=\"a\";\n";)");
  test.enter_setup(R"(FileWrite("ORD.HC",ordsrc,StrLen(ordsrc));)");
  test.enter_setup(R"("Order compile %d\n",Cmp("ORD.HC",,"ORD.BIN");)");
  test.wait_text("Order compile 0");
  const auto bytes=read("ORD.BIN","ORDER ",96);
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

  test.enter_setup("U8 *ordasm=CAlloc(128);");
  test.enter_setup(R"(CatPrint(ordasm,"asm {IMPORT b,a;DU64 b,a,b,a;}\n");)");
  test.enter_setup(R"(CatPrint(ordasm,"asm {IMPORT a;DU64 a;}\n");)");
  test.enter_setup(R"(CatPrint(ordasm,"asm {DU64 b;}\n");)");
  test.enter_setup(R"(FileWrite("IMP.HC",ordasm,StrLen(ordasm));)");
  test.enter_setup(R"("Import compile %d\n",Cmp("IMP.HC",,"IMP.BIN");)");
  test.wait_text("Import compile 0");
  const auto imported=read("IMP.BIN","GROUP ",128);
  // Later declarations lead their hash bucket and earlier imports stay visible.
  constexpr uint8_t grouped[128]={
    0xEB,0x1E,0,0,'T','O','S','B',
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x7F,
    80,0,0,0,0,0,0,0, 128,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
    11,32,0,0,0,'a',0, 11,8,0,0,0,'a',0, 11,24,0,0,0,0,
    11,0,0,0,0,'b',0, 11,16,0,0,0,0,
    11,40,0,0,0,0
  };
  Check(std::equal(imported.begin(),imported.end(),std::begin(grouped),std::end(grouped)),
        "IMP.BIN differs from the pinned import groups");
  test.enter_setup(R"(CBinFile *ordimg=Load("IMP.BIN",LDF_SILENT);)");
  test.enter_setup("I64 *ords=(ordimg(U8 *)+sizeof(CBinFile))(I64 *);");
  test.enter_setup("CHashTable *ordht=Fs->hash_table;");
  test.enter_setup(R"(CHash *ordp=HashSingleTableFind("b",ordht,HTT_IMPORT_SYS_SYM);)");
  test.enter_setup(R"(CHash *ordq=HashSingleTableFind("b",ordht,HTT_IMPORT_SYS_SYM,2);)");
  test.enter_setup(R"(CHash *ordr=HashSingleTableFind("a",ordht,HTT_IMPORT_SYS_SYM,2);)");
  test.enter_setup(R"("Order pending %d %d %d\n",!!ordp,ordq==NULL,!!ordr;)");
  test.wait_text("Order pending 1 1 1");
  test.enter_setup(R"(Load("ORD.BIN");)");
  test.enter_setup(R"(CHash *ordb=HashFind("b",Fs->hash_table,HTT_EXPORT_SYS_SYM);)");
  test.enter_setup(R"("Order value %s\n",*HashVal(ordb)(U8 **);)");
  test.wait_text("Order value b");
  test.enter_setup(R"("Order linked %d %d\n",ords[0]==HashVal(ordb),ords[2]==ords[0];)");
  test.wait_text("Order linked 1 1");
  test.enter_setup(R"("Order inherited %d\n",ords[5]==ords[0];)");
  test.wait_text("Order inherited 1");
  test.enter_setup(R"("Order a %d\n",ords[1] && ords[3]==ords[1] && ords[4]==ords[1];)");
  test.wait_text("Order a 1");

  test.vm.ResetDeadline(180s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup("U8 *fieldsrc=CAlloc(128);");
  test.enter_setup(R"(CatPrint(fieldsrc,"asm {IMPORT b,a;DU8 b+7;DU16 a;");)");
  test.enter_setup(R"(CatPrint(fieldsrc,"DU32 b-3;DU64 a+12;}\n");)");
  test.enter_setup(R"(FileWrite("FLD.HC",fieldsrc,StrLen(fieldsrc));)");
  test.enter_setup(R"("Field compile %d\n",Cmp("FLD.HC",,"FLD.BIN");)");
  test.wait_text("Field compile 0");
  const auto fields=read("FLD.BIN","FIELDS ",80);
  constexpr uint8_t expected_fields[80]={
    0xEB,0x1E,0,0,'T','O','S','B',
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x7F,
    47,0,0,0,0,0,0,0, 80,0,0,0,0,0,0,0,
    7, 0,0, 0xFD,0xFF,0xFF,0xFF, 12,0,0,0,0,0,0,0,
    7,1,0,0,0,'a',0, 11,7,0,0,0,0,
    5,0,0,0,0,'b',0, 9,3,0,0,0,0
  };
  Check(std::equal(fields.begin(),fields.end(),std::begin(expected_fields),
                    std::end(expected_fields)),
        "FLD.BIN differs from the pinned import fields");
  test.enter_setup(R"(CBinFile *ordfh=Load("FLD.BIN");)");
  test.enter_setup("U8 *ordf=ordfh(U8 *)+sizeof(CBinFile);");
  test.enter_setup("I64 ordbv=HashVal(ordb);");
  test.enter_setup(R"(CHash *orda=HashFind("a",ordht,HTT_EXPORT_SYS_SYM);)");
  test.enter_setup("I64 ordav=HashVal(orda);");
  test.enter_setup(R"("Field 8 %d\n",*ordf==ordbv(U8);)");
  test.wait_text("Field 8 1");
  test.enter_setup(R"("Field 16 %d\n",*(ordf+1)(U16i *)==ordav(U16i);)");
  test.wait_text("Field 16 1");
  test.enter_setup(R"("Field 32 %d\n",*(ordf+3)(U32i *)==ordbv(U32i);)");
  test.wait_text("Field 32 1");
  test.enter_setup(R"("Field 64 %d\n",*(ordf+7)(I64 *)==ordav;)");
  test.wait_text("Field 64 1");
  std::cout<<"AOT module bytes and grouped import resolution matched TempleOS\n";
}

static void VerifyAOTImportCalls(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *callbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("callbd->max_blk=511;BlkDevAdd(callbd,,0,1);Drv('B');");
  test.enter_setup("U8 *callsrc=CAlloc(512);");
  test.enter_setup(R"(CatPrint(callsrc,"import I64i PeerA(I64i x);\n");)");
  test.enter_setup(R"(CatPrint(callsrc,"import I64i PeerB(I64i x);\n");)");
  test.enter_setup(R"(CatPrint(callsrc,"I64i Probe(){I64i x=7;");)");
  test.enter_setup(R"(CatPrint(callsrc,"return PeerA(PeerB(x))+PeerA(x+1);}\n");)");
  // The reference reads the next token before emitting the function body.
  test.enter_setup(R"(CatPrint(callsrc,";\n");)");
  test.enter_setup(R"(CatPrint(callsrc,"%cexe {Option(0x25,ON);}\n",35);)");
  test.enter_setup(R"(CatPrint(callsrc,"I64i Wide(){return PeerA(7);}\n");)");
  test.enter_setup(R"(CatPrint(callsrc,"I64i Boundary(){return PeerB(7);}\n");)");
  test.enter_setup(R"(CatPrint(callsrc,"%cexe {Option(0x25,OFF);}\n",35);)");
  test.enter_setup(R"(FileWrite("CALL.HC",callsrc,StrLen(callsrc));)");
  test.enter_setup(R"("Calls compile %d\n",Cmp("CALL.HC",,"CALL.BIN");)");
  test.wait_text("Calls compile 0");
  test.enter_setup("I64 callsize;");
  test.enter_setup(R"(U8 *callbin=FileRead("CALL.BIN",&callsize);)");
  test.enter_setup(R"("CALLS %X %X %X\n",callbin,&callsize,&callbin;)");
  const auto fields=test.addresses("CALLS ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
  Check(size>=32 && size<=512 && test.in_memory(fields[0],size),
        "Invalid CALL.BIN address or size");
  const auto path=test.dir/"CALL.BIN";
  test.vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                  std::to_string(fields[0])+R"(,"size":)"+std::to_string(size)+
                  R"(,"filename":")"+path.string()+R"("}})");
  const auto bytes=FileRead(path);
  Check(bytes.size()==size,"Truncated CALL.BIN image");
  const auto read32=[&](size_t pos) {
    Check(pos<=bytes.size()-4,"Truncated CALL.BIN offset");
    uint32_t value=0;
    for (unsigned i=0;i<4;i++)
      value|=uint32_t(bytes[pos+i])<<(8*i);
    return value;
  };
  const size_t patch=read32(16);
  Check(patch>=32 && patch<bytes.size(),
        "Invalid CALL.BIN patch table");
  size_t pos=patch;
  size_t previous=patch;
  size_t sites=0;
  constexpr uint8_t types[]={11,8,8,8,8};
  constexpr std::string_view names[]={"PeerA","","","PeerB",""};
  while (pos<bytes.size() && bytes[pos]) {
    const auto type=bytes[pos++];
    const size_t site=32+size_t(read32(pos));
    pos+=4;
    const auto start=pos;
    while (pos<bytes.size() && bytes[pos])
      ++pos;
    Check(pos<bytes.size(),"Unterminated CALL.BIN symbol");
    const std::string_view name(reinterpret_cast<const char *>(bytes.data()+start),
                                pos++-start);
    if (type==16)
      continue;
    Check(sites<std::size(types) && type==types[sites] && name==names[sites],
          "Unexpected imported call order, name or type");
    if (!name.empty())
      previous=patch;
    Check(site>=34 && site<previous,"Call patches must run newest first in each group");
    if (type==11)
      Check(site+10<=patch && bytes[site-2]==0x48 && bytes[site-1]==0xBB &&
            bytes[site+8]==0xFF && bytes[site+9]==0xD3,
            "OPTf_USE_IMM64 call should load and call RBX");
    else
      Check(site+4<=patch && bytes[site-1]==0xE8,
            "Default imported call should use CALL rel32");
    previous=site;
    ++sites;
  }
  Check(sites==std::size(types),"Missing CALL.BIN call patches");
  std::cout<<"HolyC import groups and both call encodings matched TempleOS ("
           <<size<<" bytes)\n";

  test.enter_setup("DocClear(,1);");
  test.enter_setup("Free(callbin);*callsrc=0;");
  test.enter_setup(R"(CatPrint(callsrc,"I64i PeerA(I64i x){return x+10;}\n");)");
  test.enter_setup(R"(CatPrint(callsrc,"I64i PeerB(I64i x){return 2*x;}\n");)");
  test.enter_setup(R"(FileWrite("PEER.HC",callsrc,StrLen(callsrc));)");
  test.enter_setup(R"("Peer compile %d\n",Cmp("PEER.HC",,"PEER.BIN");)");
  test.wait_text("Peer compile 0");
  test.enter_setup(R"(Load("CALL.BIN",LDF_SILENT);)");
  test.enter_setup("CHashTable *callht=Fs->hash_table;");
  test.enter_setup(R"(CHash *calla=HashSingleTableFind("PeerA",callht,HTT_IMPORT_SYS_SYM);)");
  test.enter_setup(R"(CHash *callb=HashSingleTableFind("PeerB",callht,HTT_IMPORT_SYS_SYM);)");
  test.enter_setup(R"(CHash *calla2=HashSingleTableFind("PeerA",callht,HTT_IMPORT_SYS_SYM,2);)");
  test.enter_setup(R"("Call pending %d %d %d\n",!!calla,!!callb,!calla2;)");
  test.wait_text("Call pending 1 1 1");
  test.enter_setup(R"(Load("PEER.BIN",LDF_SILENT);)");
  test.enter_setup("I64 callexp=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(I64 callprobe=HashVal(HashFind("Probe",callht,callexp));)");
  test.enter_setup(R"(I64 callwide=HashVal(HashFind("Wide",callht,callexp));)");
  test.enter_setup(R"("Call linked %d %d\n",Call(callprobe),Call(callwide);)");
  test.wait_text("Call linked 42 17");
  test.enter_setup(R"(I64 callend=HashVal(HashFind("Boundary",callht,callexp));)");
  test.enter_setup(R"("Call boundary %d\n",Call(callend);)");
  test.wait_text("Call boundary 14");
}
