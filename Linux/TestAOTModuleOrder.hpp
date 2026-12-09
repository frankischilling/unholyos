#pragma once

static auto CaptureAOTModule(CCharacterGraphicsTest &test,const char *name,
                             const char *tag,size_t min_size,size_t max_size)
{
  test.enter_setup(std::string("aotbin=FileRead(\"")+name+"\",&aotsize);");
  test.enter_setup(std::string("\"")+tag+R"(%X %X %X\n",aotbin,&aotsize,&aotbin;)");
  const auto fields=test.addresses(tag,{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
  Check(min_size<=size && size<=max_size && test.in_memory(fields[0],size),
        (std::string("Unexpected address or size for ")+name).c_str());
  const auto path=test.dir/name;
  test.vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                  std::to_string(fields[0])+R"(,"size":)"+std::to_string(size)+
                  R"(,"filename":")"+path.string()+R"("}})");
  test.enter_setup("Free(aotbin);");
  auto bytes=FileRead(path);
  Check(bytes.size()==size,"Truncated AOT module capture");
  return bytes;
}

static void VerifyAOTModuleOrder(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *ordbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("ordbd->max_blk=511;BlkDevAdd(ordbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin;");
  auto read=[&](const char *name,const char *tag,size_t expected_size) {
    return CaptureAOTModule(test,name,tag,expected_size,expected_size);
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
  test.enter_setup("I64 aotsize;U8 *aotbin;");
  const auto bytes=CaptureAOTModule(test,"CALL.BIN","CALLS ",32,512);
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
           <<bytes.size()<<" bytes)\n";

  test.enter_setup("DocClear(,1);");
  test.enter_setup("*callsrc=0;");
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

static void VerifyAOTImportData(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *databd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("databd->max_blk=511;BlkDevAdd(databd,,0,1);Drv('B');");
  test.enter_setup("U8 *datasrc=CAlloc(128);");
  test.enter_setup(R"(CatPrint(datasrc,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(datasrc,"I64i ImportPeek(){AotWatch++;\n");)");
  test.enter_setup(R"(CatPrint(datasrc,"return AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("DATA.HC",datasrc,StrLen(datasrc));)");
  test.enter_setup(R"("Data compile %d\n",Cmp("DATA.HC",,"DATA.BIN");)");
  test.wait_text("Data compile 0");
  test.enter_setup("I64 aotsize;U8 *aotbin;");
  const auto bytes=CaptureAOTModule(test,"DATA.BIN","DATA ",112,112);
  constexpr uint8_t code[]={
    0x55,0x48,0x8B,0xEC,
    0xB8,0,0,0,0,0x48,0x63,0xC0,0x48,0xFF,0,
    0xB8,0,0,0,0,0x48,0x63,0xC0,0x48,0x8B,0,0x5D,0xC3
  };
  constexpr uint8_t patches[]={
    16,0,0,0,0,'I','m','p','o','r','t','P','e','e','k',0,
    9,16,0,0,0,'A','o','t','W','a','t','c','h',0,
    9,5,0,0,0,0, 0
  };
  Check(ReadLE(bytes,16,8)==64 &&
        std::equal(std::begin(code),std::end(code),bytes.begin()+32) &&
        std::equal(std::begin(patches),std::end(patches),bytes.begin()+64),
        "DATA.BIN differs from the pinned global import instructions or patches");

  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(datasrc,"I64i AotWatch=39;\n");)");
  test.enter_setup(R"(FileWrite("VAL.HC",datasrc,StrLen(datasrc));)");
  test.enter_setup(R"("Value compile %d\n",Cmp("VAL.HC",,"VAL.BIN");)");
  test.wait_text("Value compile 0");
  test.enter_setup(R"(Load("DATA.BIN",LDF_SILENT);)");
  test.enter_setup("CHashTable *dataht=Fs->hash_table;");
  test.enter_setup("I64 datapend=HTT_IMPORT_SYS_SYM,dataexp=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(CHash *found=HashSingleTableFind("AotWatch",dataht,datapend);)");
  test.enter_setup(R"(CHash *extra=HashSingleTableFind("AotWatch",dataht,datapend,2);)");
  test.enter_setup(R"("Data pending %d %d\n",!!found,!extra;)");
  test.wait_text("Data pending 1 1");
  test.enter_setup(R"(Load("VAL.BIN",LDF_SILENT);)");
  test.enter_setup(R"(I64 datapeek=HashVal(HashFind("ImportPeek",dataht,dataexp));)");
  test.enter_setup(R"("Data value %d\n",Call(datapeek);)");
  test.wait_text("Data value 40");
  test.enter_setup(R"("Data again %d\n",Call(datapeek);)");
  test.wait_text("Data again 41");
  std::cout<<"Global import instructions, patch group and late linking matched TempleOS\n";
}

static void VerifyAOTImportPower(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *powbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("powbd->max_blk=511;BlkDevAdd(powbd,,0,1);Drv('B');");
  test.enter_setup("U8 *powsrc=CAlloc(512);");
  test.enter_setup(R"(CatPrint(powsrc,"asm {IMPORT SYS_POW;DU64 SYS_POW;}\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"asm {DU64 SYS_POW;}\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"F64 AotPow(F64 x,F64 y){\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"return x%cy+(x+1)%cy;};\n",96,96);)");
  test.enter_setup(R"(CatPrint(powsrc,"%cexe {Option(0x25,ON);}\n",35);)");
  test.enter_setup(R"(CatPrint(powsrc,"F64 AotPowWide(F64 x,F64 y){\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"return x%cy;}\n",96);)");
  test.enter_setup(R"(CatPrint(powsrc,"I64i PowCheck(){\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"return AotPow(2,3)+AotPowWide(2,3);}\n");)");
  test.enter_setup(R"(FileWrite("POW.HC",powsrc,StrLen(powsrc));)");
  test.enter_setup(R"("Power compile %d\n",Cmp("POW.HC",,"POW.BIN");)");
  test.wait_text("Power compile 0");
  test.enter_setup("I64 aotsize;U8 *aotbin;");
  const auto bytes=CaptureAOTModule(test,"POW.BIN","POWER ",32,1024);
  const size_t patch=ReadLE(bytes,16,8);
  Check(patch>=32 && patch<bytes.size(),"Invalid POW.BIN patch table");
  size_t sites=0,previous=patch;
  constexpr uint8_t types[]={11,11,11,8,8};
  for (size_t pos=patch;pos<bytes.size() && bytes[pos];) {
    const auto type=bytes[pos++];
    const size_t rip=ReadLE(bytes,pos,4);
    pos+=4;
    const auto start=pos;
    while (pos<bytes.size() && bytes[pos])
      ++pos;
    Check(pos<bytes.size(),"Unterminated POW.BIN symbol");
    const std::string_view name(reinterpret_cast<const char *>(bytes.data()+start),
                                pos++-start);
    if (type==16)
      continue;
    Check(sites<std::size(types) && type==types[sites] &&
          name==(sites ? "" : "SYS_POW"),"Unexpected POW.BIN import group");
    const size_t site=32+rip;
    if (sites<2)
      Check(rip==sites*8,"Power assembler sites should come first in source order");
    else {
      Check(site>=34 && site<previous,"Power call sites must run newest first");
      if (type==11)
        Check(site+10<=patch && bytes[site-2]==0x48 && bytes[site-1]==0xBB &&
              bytes[site+8]==0xFF && bytes[site+9]==0xD3,
              "Wide power call should load and call RBX");
      else
        Check(site+4<=patch && bytes[site-1]==0xE8 &&
              ReadLE(bytes,site,4)==0u-static_cast<uint32_t>(rip+4),
              "Default power call should target module offset zero before loading");
      previous=site;
    }
    ++sites;
  }
  Check(sites==std::size(types),"Missing POW.BIN import sites");

  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(Load("POW.BIN",LDF_SILENT);)");
  test.enter_setup("CHashTable *powht=Fs->hash_table;");
  test.enter_setup("I64 powexp=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(I64 powcheck=HashVal(HashFind("PowCheck",powht,powexp));)");
  test.enter_setup(R"("Power result %d\n",Call(powcheck);)");
  // The reference sum is just below 43 and truncates to 42.
  test.wait_text("Power result 42");

  test.vm.ResetDeadline(180s);
  test.enter_setup("DocClear(,1);*powsrc=0;");
  test.enter_setup(R"(CatPrint(powsrc,"asm {SYS_POW::\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"MOV RAX,0x402A000000000000\nRET\n}\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"F64 LocalPow(F64 x,F64 y){\n");)");
  test.enter_setup(R"(CatPrint(powsrc,"return x%cy;}\n",96);)");
  test.enter_setup(R"(CatPrint(powsrc,"I64i LocalPowCheck(){return LocalPow(2,3);}\n");)");
  test.enter_setup(R"(FileWrite("LOCAL.HC",powsrc,StrLen(powsrc));)");
  test.enter_setup(R"("Local compile %d\n",Cmp("LOCAL.HC",,"LOCAL.BIN");)");
  test.wait_text("Local compile 0");
  const auto local=CaptureAOTModule(test,"LOCAL.BIN","LOCAL ",32,512);
  size_t pos=ReadLE(local,16,8);
  Check(pos>=32 && pos<local.size(),"Invalid LOCAL.BIN patch table");
  while (pos<local.size() && local[pos]) {
    Check(local[pos]==16,"Module-local SYS_POW should use a resolved call");
    pos+=5;
    while (pos<local.size() && local[pos])
      ++pos;
    Check(pos<local.size(),"Unterminated LOCAL.BIN symbol");
    ++pos;
  }
  test.enter_setup(R"(Load("LOCAL.BIN",LDF_SILENT);)");
  test.enter_setup(R"(CHash *localpow=HashFind("LocalPowCheck",powht,powexp);)");
  test.enter_setup(R"("Local power %d\n",Call(HashVal(localpow));)");
  test.wait_text("Local power 13");
  std::cout<<"Power call encodings, shared symbol patches and execution matched TempleOS\n";
}

static void VerifyAOTAsmImportExpr(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *exbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("exbd->max_blk=511;BlkDevAdd(exbd,,0,1);Drv('B');");
  test.enter_setup("U8 *exsrc=CAlloc(256);");
  test.enter_setup(R"(CatPrint(exsrc,"asm {IMPORT Target;\n");)");
  test.enter_setup(R"(CatPrint(exsrc,"Slot::\nDU64 12-Target;\n");)");
  test.enter_setup(R"(CatPrint(exsrc,"CallPlus::\nCALL Target+5\nRET\n");)");
  test.enter_setup(R"(CatPrint(exsrc,"JumpMinus::\nJMP Target-3\n}\n");)");
  test.enter_setup(R"(FileWrite("EXPR.HC",exsrc,StrLen(exsrc));)");
  test.enter_setup(R"("Expr compile %d\n",Cmp("EXPR.HC",,"EXPR.BIN");)");
  test.wait_text("Expr compile 0");
  test.enter_setup("I64 aotsize;U8 *aotbin;");
  const auto bytes=CaptureAOTModule(test,"EXPR.BIN","EXPR ",112,112);
  constexpr uint8_t code[]{
    12,0,0,0,0,0,0,0, 0xE8,5,0,0,0,0xC3, 0xEB,0xFD
  };
  constexpr uint8_t patches[]{
    16,14,0,0,0,'J','u','m','p','M','i','n','u','s',0,
    16,0,0,0,0,'S','l','o','t',0,
    16,8,0,0,0,'C','a','l','l','P','l','u','s',0,
    11,0,0,0,0,'T','a','r','g','e','t',0,
    8,9,0,0,0,0, 4,15,0,0,0,0, 0
  };
  Check(ReadLE(bytes,16,8)==48 &&
        std::equal(std::begin(code),std::end(code),bytes.begin()+32) &&
        std::equal(std::begin(patches),std::end(patches),bytes.begin()+48),
        "EXPR.BIN differs from the pinned imported expressions");

  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(exsrc,"I64i Target(){return 37;}\n");)");
  test.enter_setup(R"(FileWrite("TARGET.HC",exsrc,StrLen(exsrc));)");
  test.enter_setup(R"("Target compile %d\n",Cmp("TARGET.HC",,"TARGET.BIN");)");
  test.wait_text("Target compile 0");
  test.enter_setup(R"(Load("EXPR.BIN",LDF_SILENT);)");
  test.enter_setup(R"(Load("TARGET.BIN",LDF_SILENT);)");
  test.enter_setup("CHashTable *exht=Fs->hash_table;");
  test.enter_setup("I64 exexp=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(I64 excall=HashVal(HashFind("CallPlus",exht,exexp));)");
  test.enter_setup(R"(I64 exjump=HashVal(HashFind("JumpMinus",exht,exexp));)");
  test.enter_setup(R"(I64 exslot=HashVal(HashFind("Slot",exht,exexp));)");
  test.enter_setup(R"(I64 extgt=HashVal(HashFind("Target",exht,exexp));)");
  test.enter_setup(R"("Call result %d\n",Call(excall);)");
  test.wait_text("Call result 37");
  test.enter_setup(R"("Slot patched %d\n",*exslot(I64 *)==extgt;)");
  test.wait_text("Slot patched 1");
  test.enter_setup("U8 exdisp=extgt-exjump-2;");
  test.enter_setup(R"("Jump patched %d\n",*(exjump+1)(U8 *)==exdisp;)");
  test.wait_text("Jump patched 1");
  std::cout<<"Imported assembler expressions and late binding matched TempleOS\n";
}

static void VerifyAOTTypedAsmImport(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *typedbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("typedbd->max_blk=511;BlkDevAdd(typedbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin,*typedsrc=CAlloc(256);");
  test.enter_setup(R"(CatPrint(typedsrc,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"asm {DU64 &AotWatch+5;\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"DU64 7-&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"DU64 2 DUP (&AotWatch);}\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"I64i ImportPeek(){return AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("TYPED.HC",typedsrc,StrLen(typedsrc));)");
  test.enter_setup(R"("Typed compile %d\n",Cmp("TYPED.HC",,"TYPED.BIN");)");
  test.wait_text("Typed compile 0");
  const auto bytes=CaptureAOTModule(test,"TYPED.BIN","TYPED ",144,144);
  constexpr uint8_t patches[]={
    16,32,0,0,0,'I','m','p','o','r','t','P','e','e','k',0,
    9,37,0,0,0,'A','o','t','W','a','t','c','h',0,
    9,17,0,0,0,0, 9,9,0,0,0,0, 9,1,0,0,0,0, 0
  };
  Check(ReadLE(bytes,16,8)==88 &&
        ReadLE(bytes,32,8)==40 && ReadLE(bytes,40,8)==56 &&
        ReadLE(bytes,48,8)==0 && ReadLE(bytes,56,8)==0 &&
        std::equal(std::begin(patches),std::end(patches),bytes.begin()+88),
        "TYPED.BIN differs from the pinned typed data or patch group");

  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(typedsrc,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"I64i ImportPeek(){\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"asm {JMP SkipData\nDU64 &AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"SkipData:}return AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("INLINE.HC",typedsrc,StrLen(typedsrc));)");
  test.enter_setup(R"("Inline compile %d\n",Cmp("INLINE.HC",,"INLINE.BIN");)");
  test.wait_text("Inline compile 0");
  const auto inlined=CaptureAOTModule(test,"INLINE.BIN","INLINE ",112,112);
  constexpr uint8_t inline_code[]={
    0x55,0x48,0x8B,0xEC, 0xEB,8, 0,0,0,0,0,0,0,0,
    0xB8,0,0,0,0,0x48,0x63,0xC0,0x48,0x8B,0,0x5D,0xC3
  };
  constexpr uint8_t inline_patches[]={
    16,0,0,0,0,'I','m','p','o','r','t','P','e','e','k',0,
    9,15,0,0,0,'A','o','t','W','a','t','c','h',0, 9,3,0,0,0,0, 0
  };
  // The reference records the inline expression site relative to its block.
  Check(ReadLE(inlined,16,8)==64 &&
        std::equal(std::begin(inline_code),std::end(inline_code),inlined.begin()+32) &&
        std::equal(std::begin(inline_patches),std::end(inline_patches),
                    inlined.begin()+64),
        "INLINE.BIN differs from the pinned code, inline data or patch group");

  test.vm.ResetDeadline(180s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(typedsrc,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"asm {TypedImm::\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"MOV EAX,&AotWatch+3\nRET\n");)");
  test.enter_setup(R"(CatPrint(typedsrc,"DU64 (&AotWatch)(U8 *)+5;\n}\n");)");
  test.enter_setup(R"(FileWrite("IMM.HC",typedsrc,StrLen(typedsrc));)");
  test.enter_setup(R"("Imm compile %d\n",Cmp("IMM.HC",,"IMM.BIN");)");
  test.wait_text("Imm compile 0");
  const auto immediate=CaptureAOTModule(test,"IMM.BIN","IMM ",96,96);
  constexpr uint8_t imm_code[]={0xB8,24,0,0,0,0xC3, 5,0,0,0,0,0,0,0};
  constexpr uint8_t imm_patches[]={
    16,0,0,0,0,'T','y','p','e','d','I','m','m',0,
    9,7,0,0,0,'A','o','t','W','a','t','c','h',0, 9,1,0,0,0,0, 0
  };
  Check(ReadLE(immediate,16,8)==46 &&
        std::equal(std::begin(imm_code),std::end(imm_code),immediate.begin()+32) &&
        std::equal(std::begin(imm_patches),std::end(imm_patches),immediate.begin()+46),
        "IMM.BIN differs from the pinned instruction, cast data or patch group");

  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(typedsrc,"I64i AotWatch=37;\n");)");
  test.enter_setup(R"(FileWrite("VALUE.HC",typedsrc,StrLen(typedsrc));)");
  test.enter_setup(R"("Value compile %d\n",Cmp("VALUE.HC",,"VALUE.BIN");)");
  test.wait_text("Value compile 0");
  test.enter_setup(R"(CBinFile *typedimg=Load("TYPED.BIN",LDF_SILENT);)");
  test.enter_setup(R"(Load("IMM.BIN",LDF_SILENT);)");
  test.enter_setup("U8 *typeddata=typedimg(U8 *)+sizeof(CBinFile);");
  test.enter_setup("CHashTable *typedht=Fs->hash_table;");
  test.enter_setup("I64 typedexp=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(Load("VALUE.BIN",LDF_SILENT);)");
  test.enter_setup(R"(I64 typedaddr=HashVal(HashFind("AotWatch",typedht,typedexp));)");
  test.enter_setup(R"(I64 typedpeek=HashVal(HashFind("ImportPeek",typedht,typedexp));)");
  test.enter_setup(R"("Typed add %d\n",*(typeddata+1)(U32i *)==typedaddr;)");
  test.wait_text("Typed add 1");
  test.enter_setup(R"("Typed sub %d\n",*(typeddata+9)(U32i *)==typedaddr;)");
  test.wait_text("Typed sub 1");
  test.enter_setup(R"("Typed dup %d\n",*(typeddata+17)(U32i *)==typedaddr;)");
  test.wait_text("Typed dup 1");
  test.enter_setup(R"("Typed copy %d\n",*(typeddata+24)(I64 *)==0;)");
  test.wait_text("Typed copy 1");
  test.enter_setup(R"("Typed value %d\n",Call(typedpeek);)");
  test.wait_text("Typed value 37");
  test.enter_setup(R"(I64 typedimm=HashVal(HashFind("TypedImm",typedht,typedexp));)");
  test.enter_setup(R"("Typed imm %d\n",Call(typedimm)==typedaddr;)");
  test.wait_text("Typed imm 1");
  std::cout<<"Typed assembly data, patch groups and top-level late linking matched TempleOS\n";
}

static void VerifyAOTAsmLabelDistances(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *distbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("distbd->max_blk=511;BlkDevAdd(distbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin,*distsrc=CAlloc(512);");
  test.enter_setup(R"(CatPrint(distsrc,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"asm {StartMark:\nDU64 17;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 &AotWatch+(EndMark-StartMark);\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"EndMark:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 &AotWatch+(EndMark-StartMark);\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 &AotWatch+((NextMark-EndMark)*2);}\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"asm {NextMark:\nDU64 23;}\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"I64i ImportPeek(){return AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("DIST.HC",distsrc,StrLen(distsrc));)");
  test.enter_setup(R"("Distance compile %d\n",Cmp("DIST.HC",,"DIST.BIN");)");
  test.wait_text("Distance compile 0");
  const auto bytes=CaptureAOTModule(test,"DIST.BIN","DIST ",160,160);
  constexpr uint64_t data[]={17,128,19,128,384,23};
  constexpr uint8_t patches[]={
    16,48,0,0,0,'I','m','p','o','r','t','P','e','e','k',0,
    9,53,0,0,0,'A','o','t','W','a','t','c','h',0,
    9,33,0,0,0,0, 9,25,0,0,0,0, 9,9,0,0,0,0, 0
  };
  for (size_t i=0;i<std::size(data);i++)
    Check(ReadLE(bytes,32+i*8,8)==data[i],"DIST.BIN has a different label distance");
  Check(ReadLE(bytes,16,8)==104 &&
        std::equal(std::begin(patches),std::end(patches),bytes.begin()+104),
        "DIST.BIN differs from the pinned import group");

  test.vm.ResetDeadline(180s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(distsrc,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"asm {MarkStart:\nDU64 17;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"MarkAfter:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 (MarkAfter-MarkStart)+&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 (MarkAfter-MarkStart)-&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 &AotWatch-(MarkAfter-MarkStart);\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"DU64 (LaterMark-MarkStart)+&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(distsrc,"LaterMark:\nDU64 23;}\n");)");
  test.enter_setup(R"(FileWrite("ORDER.HC",distsrc,StrLen(distsrc));)");
  test.enter_setup(R"("Order compile %d\n",Cmp("ORDER.HC",,"ORDER.BIN");)");
  test.wait_text("Order compile 0");
  const auto ordered=CaptureAOTModule(test,"ORDER.BIN","ORDER ",128,128);
  constexpr uint8_t ordered_patches[]={
    9,72,0,0,0,'A','o','t','W','a','t','c','h',0,
    9,33,0,0,0,0, 9,61,0,0,0,0, 9,53,0,0,0,0, 0
  };
  // For a distance on the left, TempleOS records the import instruction
  // after the code that computes and scales the distance.
  Check(ReadLE(ordered,16,8)==88 &&
        ReadLE(ordered,48,8)==64 && ReadLE(ordered,56,8)==64 &&
        ReadLE(ordered,64,8)==uint64_t(-64) && ReadLE(ordered,72,8)==384 &&
        std::equal(std::begin(ordered_patches),std::end(ordered_patches),
                   ordered.begin()+88),
        "ORDER.BIN differs from the pinned operand order or patch group");

  test.vm.ResetDeadline(180s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(distsrc,"I64i AotWatch=37;\n");)");
  test.enter_setup(R"(FileWrite("VALUE.HC",distsrc,StrLen(distsrc));)");
  test.enter_setup(R"("Value compile %d\n",Cmp("VALUE.HC",,"VALUE.BIN");)");
  test.wait_text("Value compile 0");
  test.enter_setup(R"(CBinFile *distimg=Load("DIST.BIN",LDF_SILENT);)");
  test.enter_setup("U8 *distdata=distimg(U8 *)+sizeof(CBinFile);");
  test.enter_setup("CHashTable *distht=Fs->hash_table;I64 ex=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(Load("VALUE.BIN",LDF_SILENT);)");
  test.enter_setup(R"(I64 distaddr=HashVal(HashFind("AotWatch",distht,ex));)");
  test.enter_setup(R"("Forward patch %d\n",*(distdata+9)(U32i *)==distaddr;)");
  test.wait_text("Forward patch 1");
  test.enter_setup(R"("Backward patch %d\n",*(distdata+25)(U32i *)==distaddr;)");
  test.wait_text("Backward patch 1");
  test.enter_setup(R"("Later block patch %d\n",*(distdata+33)(U32i *)==distaddr;)");
  test.wait_text("Later block patch 1");
  test.enter_setup(R"(I64 distpeek=HashVal(HashFind("ImportPeek",distht,ex));)");
  test.enter_setup(R"("Distance value %d\n",Call(distpeek);)");
  test.wait_text("Distance value 37");
  std::cout<<"AOT label distances, import patches and late linking matched TempleOS\n";
}

static void VerifyAsmLabelSums(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *sumbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("sumbd->max_blk=511;BlkDevAdd(sumbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin,*sum=CAlloc(512);");
  test.enter_setup(R"(CatPrint(sum,"asm {SJA:\nDU64 17;\nSJB:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(sum,"SJC:\nDU64 23;\nSJD:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(sum,"JitSums::\nDU64 (SJB-SJA)+(SJD-SJC);\n");)");
  test.enter_setup(R"(CatPrint(sum,"DU64 (SJE-SJD)-(SJB-SJA);\n");)");
  test.enter_setup(R"(CatPrint(sum,"SJE:\nDU64 31;}\n");)");
  test.enter_setup(R"(FileWrite("JITSUM.HC",sum,StrLen(sum));)");
  test.enter_setup(R"(ExeFile("JITSUM.HC");)");
  test.enter_setup("I64 *js=JitSums(I64 *);");
  test.enter_setup(R"("JIT distances %d %d\n",js[0],js[1];)");
  test.wait_text("JIT distances 16 16");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(sum,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(sum,"asm {L0:\nDU64 17;\nL1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(sum,"L2:\nDU64 23;\nL3:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(sum,"DU64 &AotWatch+((L1-L0)+(L3-L2));\n");)");
  test.enter_setup(R"(CatPrint(sum,"DU64 &AotWatch+((L4-L3)-(L1-L0));}\n");)");
  test.enter_setup(R"(CatPrint(sum,"asm {L4:\nDU64 31;}\n");)");
  test.enter_setup(R"(CatPrint(sum,"I64i ImportPeek(){return AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("SUM.HC",sum,StrLen(sum));)");
  test.enter_setup(R"("Sum compile %d\n",Cmp("SUM.HC",,"SUM.BIN");)");
  test.wait_text("Sum compile 0");
  const auto bytes=CaptureAOTModule(test,"SUM.BIN","SUM ",160,160);
  constexpr uint64_t data[]={17,19,23,29,128,128,31};
  constexpr uint8_t patches[]={
    16,56,0,0,0,'I','m','p','o','r','t','P','e','e','k',0,
    9,61,0,0,0,'A','o','t','W','a','t','c','h',0,
    9,41,0,0,0,0, 9,33,0,0,0,0, 0
  };
  for (size_t i=0;i<std::size(data);i++)
    Check(ReadLE(bytes,32+i*8,8)==data[i],"SUM.BIN has a different label expression value");
  Check(ReadLE(bytes,16,8)==112 &&
        std::equal(std::begin(patches),std::end(patches),bytes.begin()+112),
        "SUM.BIN differs from the pinned import group");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(sum,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(sum,"asm {M0:\nDU64 17;\nM1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(sum,"M2:\nDU64 23;\nM3:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(sum,"DU64 ((M1-M0)+(M3-M2))+&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(sum,"DU64 ((M1-M0)-(M3-M2))-&AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("ORDER.HC",sum,StrLen(sum));)");
  test.enter_setup(R"("Order compile %d\n",Cmp("ORDER.HC",,"ORDER.BIN");)");
  test.wait_text("Order compile 0");
  const auto ordered=CaptureAOTModule(test,"ORDER.BIN","ORDER ",112,112);
  constexpr uint8_t ordered_patches[]={
    9,114,0,0,0,'A','o','t','W','a','t','c','h',0, 9,103,0,0,0,0, 0
  };
  Check(ReadLE(ordered,16,8)==80 && ReadLE(ordered,64,8)==128 &&
        ReadLE(ordered,72,8)==0 &&
        std::equal(std::begin(ordered_patches),std::end(ordered_patches),
                   ordered.begin()+80),
        "ORDER.BIN differs from the pinned operand order or patch group");

  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(sum,"I64i AotWatch=37;\n");)");
  test.enter_setup(R"(FileWrite("VALUE.HC",sum,StrLen(sum));)");
  test.enter_setup(R"("Value compile %d\n",Cmp("VALUE.HC",,"VALUE.BIN");)");
  test.wait_text("Value compile 0");
  test.enter_setup(R"(CBinFile *sumimg=Load("SUM.BIN",LDF_SILENT);)");
  test.enter_setup("U8 *sumdata=sumimg(U8 *)+sizeof(CBinFile);");
  test.enter_setup("CHashTable *sumht=Fs->hash_table;I64 ex=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(Load("VALUE.BIN",LDF_SILENT);)");
  test.enter_setup(R"(I64 sumaddr=HashVal(HashFind("AotWatch",sumht,ex));)");
  test.enter_setup(R"("Sum patch %d\n",*(sumdata+33)(U32i *)==sumaddr;)");
  test.wait_text("Sum patch 1");
  test.enter_setup(R"("Difference patch %d\n",*(sumdata+41)(U32i *)==sumaddr;)");
  test.wait_text("Difference patch 1");
  test.enter_setup(R"(I64 sumpeek=HashVal(HashFind("ImportPeek",sumht,ex));)");
  test.enter_setup(R"("Sum value %d\n",Call(sumpeek);)");
  test.wait_text("Sum value 37");
  std::cout<<"Compound assembly label distances matched TempleOS in JIT and AOT\n";
}

static void VerifyAsmLabelChains(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *chainbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("chainbd->max_blk=511;BlkDevAdd(chainbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin,*chain=CAlloc(512);");
  test.enter_setup(R"(CatPrint(chain,"asm {S0:\nDU64 17;\nS1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(chain,"S2:\nDU64 23;\nS3:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(chain,"JitChains::\nDU64 S1+S3-S0-S2;\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 S4+S1-S2-S3;\nDU64 S1+S3-S0;\n");)");
  test.enter_setup(R"(CatPrint(chain,"S4:\nDU64 31;\nDU64 S0+S1+S2;}\n");)");
  test.enter_setup(R"(FileWrite("JITCHAIN.HC",chain,StrLen(chain));)");
  test.enter_setup(R"(ExeFile("JITCHAIN.HC");)");
  test.enter_setup("I64 *jca=JitChains(I64 *);");
  test.enter_setup(R"("JIT chains %d %d\n",jca[0],jca[1];)");
  test.wait_text("JIT chains 16 24");
  test.enter_setup(R"("JIT addresses %d %d\n",jca[2]==jca,jca[4]==jca-1;)");
  test.wait_text("JIT addresses 1 1");

  test.enter_setup(R"(StrCpy(chain,"asm {PrivateMark:\nDU64 17;\n");)");
  test.enter_setup(R"(CatPrint(chain,"FirstScope::\nDU64 PrivateMark;}\n");)");
  test.enter_setup(R"(CatPrint(chain,"asm {PrivateMark:\nDU64 23;\n");)");
  test.enter_setup(R"(CatPrint(chain,"SecondScope::\nDU64 PrivateMark;}\n");)");
  test.enter_setup(R"(FileWrite("SCOPE.HC",chain,StrLen(chain));ExeFile("SCOPE.HC");)");
  test.enter_setup("I64 *sfirst=FirstScope(I64 *),*snext=SecondScope(I64 *);");
  test.enter_setup(R"("First scope %d %d\n",*sfirst==sfirst-1,sfirst[-1];)");
  test.wait_text("First scope 1 17");
  test.enter_setup(R"("Second scope %d %d\n",*snext==snext-1,snext[-1];)");
  test.wait_text("Second scope 1 23");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(chain,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(chain,"asm {L0:\nDU64 17;\nL1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(chain,"L2:\nDU64 23;\nL3:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 L1+L3-L0;\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 &AotWatch+(L1+L3-L0-L2);\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 &AotWatch+(L4+L1-L2-L3);}\n");)");
  test.enter_setup(R"(CatPrint(chain,"asm {L4:\nDU64 31;}\n");)");
  test.enter_setup(R"(CatPrint(chain,"I64i ImportPeek(){return AotWatch;}\n");)");
  test.enter_setup(R"(FileWrite("CHAIN.HC",chain,StrLen(chain));)");
  test.enter_setup(R"("Chain compile %d\n",Cmp("CHAIN.HC",,"CHAIN.BIN");)");
  test.wait_text("Chain compile 0");
  const auto bytes=CaptureAOTModule(test,"CHAIN.BIN","CHAIN ",176,176);
  constexpr uint64_t data[]={17,19,23,29,32,128,192,31};
  constexpr uint8_t patches[]={
    20,1,0,0,0,0, 32,0,0,0,
    16,64,0,0,0,'I','m','p','o','r','t','P','e','e','k',0,
    9,69,0,0,0,'A','o','t','W','a','t','c','h',0,
    9,49,0,0,0,0, 9,41,0,0,0,0, 0
  };
  for (size_t i=0;i<std::size(data);i++)
    Check(ReadLE(bytes,32+i*8,8)==data[i],"CHAIN.BIN differs in label expression data");
  Check(ReadLE(bytes,16,8)==120 &&
        std::equal(std::begin(patches),std::end(patches),bytes.begin()+120),
        "CHAIN.BIN differs from the pinned absolute and import patches");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(chain,"import I64i AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(chain,"asm {TCA:\nDU64 17;\nTCB:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(chain,"TCC:\nDU64 23;\nTCD:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 (TCB+TCD-TCA-TCC)+&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 (TCE+TCB-TCC-TCD)+&AotWatch;\n");)");
  test.enter_setup(R"(CatPrint(chain,"TCE:\nDU64 31;}\n");)");
  test.enter_setup(R"(FileWrite("ORDER.HC",chain,StrLen(chain));)");
  test.enter_setup(R"("Order compile %d\n",Cmp("ORDER.HC",,"ORDER.BIN");)");
  test.wait_text("Order compile 0");
  const auto ordered=CaptureAOTModule(test,"ORDER.BIN","ORDER ",112,112);
  constexpr uint8_t ordered_patches[]={
    9,107,0,0,0,'A','o','t','W','a','t','c','h',0, 9,104,0,0,0,0, 0
  };
  Check(ReadLE(ordered,16,8)==88 && ReadLE(ordered,64,8)==128 &&
        ReadLE(ordered,72,8)==128 &&
        std::equal(std::begin(ordered_patches),std::end(ordered_patches),
                   ordered.begin()+88),
        "ORDER.BIN differs from the pinned label order or patch group");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(chain,"I64i InlineVal(){asm {JMP InlineDone\n");)");
  test.enter_setup(R"(CatPrint(chain,"LocA:\nDU64 17;\nLocB:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(chain,"LocC:\nDU64 23;\nDU64 LocB+LocC-LocA;\n");)");
  test.enter_setup(R"(CatPrint(chain,"InlineDone:}\nreturn 37;}\n");)");
  test.enter_setup(R"(FileWrite("INLINE.HC",chain,StrLen(chain));)");
  test.enter_setup(R"("Inline compile %d\n",Cmp("INLINE.HC",,"INLINE.BIN");)");
  test.wait_text("Inline compile 0");
  const auto inlined=CaptureAOTModule(test,"INLINE.BIN","INLINE ",112,112);
  constexpr uint8_t inline_patches[]={
    20,1,0,0,0,0, 30,0,0,0,
    16,0,0,0,0,'I','n','l','i','n','e','V','a','l',0, 0
  };
  Check(ReadLE(inlined,16,8)==80 && ReadLE(inlined,62,8)==30 &&
        std::equal(std::begin(inline_patches),std::end(inline_patches),
                   inlined.begin()+80),
        "INLINE.BIN differs from the pinned absolute address or patch");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(chain,"I64i AotWatch=37;\n");)");
  test.enter_setup(R"(FileWrite("VALUE.HC",chain,StrLen(chain));)");
  test.enter_setup(R"("Value compile %d\n",Cmp("VALUE.HC",,"VALUE.BIN");)");
  test.wait_text("Value compile 0");
  test.enter_setup(R"(CBinFile *chainimg=Load("CHAIN.BIN",LDF_SILENT);)");
  test.enter_setup("U8 *cdata=chainimg(U8 *)+sizeof(CBinFile);");
  test.enter_setup("CHashTable *cht=Fs->hash_table;I64 ex=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(Load("VALUE.BIN",LDF_SILENT);)");
  test.enter_setup(R"(I64 caddr=HashVal(HashFind("AotWatch",cht,ex));)");
  test.enter_setup(R"("Chain address %d\n",*(cdata+32)(I64 *)==cdata+32;)");
  test.wait_text("Chain address 1");
  test.enter_setup(R"("Chain patch %d\n",*(cdata+41)(U32i *)==caddr;)");
  test.wait_text("Chain patch 1");
  test.enter_setup(R"("Forward chain patch %d\n",*(cdata+49)(U32i *)==caddr;)");
  test.wait_text("Forward chain patch 1");
  test.enter_setup(R"(I64 cpeek=HashVal(HashFind("ImportPeek",cht,ex));)");
  test.enter_setup(R"("Chain value %d\n",Call(cpeek);)");
  test.wait_text("Chain value 37");
  test.enter_setup(R"(CBinFile *inimg=Load("INLINE.BIN",LDF_SILENT);)");
  test.enter_setup("U8 *indata=inimg(U8 *)+sizeof(CBinFile);");
  test.enter_setup(R"("Inline address %d\n",*(indata+30)(I64 *)==indata+30;)");
  test.wait_text("Inline address 1");
  test.enter_setup(R"(I64 inpeek=HashVal(HashFind("InlineVal",cht,ex));)");
  test.enter_setup(R"("Inline value %d\n",Call(inpeek);)");
  test.wait_text("Inline value 37");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(chain,"import I64i AotNext;\n");)");
  test.enter_setup(R"(CatPrint(chain,"asm {L0:\nDU64 17;\nL1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(chain,"L2:\nDU64 23;\nL3:\nDU64 29;\n");)");
  test.enter_setup(R"(CatPrint(chain,"DU64 &AotNext+L1+L3-L0-L2;}\n");)");
  test.enter_setup(R"(FileWrite("UNGROUP.HC",chain,StrLen(chain));)");
  test.enter_setup(R"("Ungrouped compile %d\n",Cmp("UNGROUP.HC",,"UNGROUP.BIN");)");
  test.wait_text("Ungrouped compile 0");
  const auto ungrouped=CaptureAOTModule(test,"UNGROUP.BIN","UNGROUP ",96,96);
  constexpr uint8_t ungrouped_patches[]={
    9,33,0,0,0,'A','o','t','N','e','x','t',0, 0
  };
  Check(ReadLE(ungrouped,16,8)==72 && ReadLE(ungrouped,64,8)==128 &&
        std::equal(std::begin(ungrouped_patches),std::end(ungrouped_patches),
                   ungrouped.begin()+72),
        "UNGROUP.BIN differs from the pinned typed addend or import patch");
  std::cout<<"Assembly label chains matched TempleOS in JIT and AOT\n";
}

static void VerifyAsmLabelProducts(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *prodbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("prodbd->max_blk=511;BlkDevAdd(prodbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin,*prod=CAlloc(512);");
  auto labels=[&] {
    test.enter_setup(R"(CatPrint(prod,"L0:\nDU64 17;\nL1:\nDU64 19;\n");)");
    test.enter_setup(R"(CatPrint(prod,"L2:\nDU64 23;\nL3:\nDU64 29;\n");)");
  };
  auto products=[&] {
    test.enter_setup(R"(CatPrint(prod,"DU64 (L1+L3)*2;\nDU64 L1*2;\n");)");
    test.enter_setup(R"(CatPrint(prod,"DU64 (L1+L3-L0)*2;\nDU64 (L1-L0)*2;\n");)");
  };
  test.enter_setup(R"(StrCpy(prod,"asm {");)");
  labels();
  test.enter_setup(R"(CatPrint(prod,"JitProducts::\n");)");
  products();
  test.enter_setup(R"(CatPrint(prod,"}\n");)");
  test.enter_setup(R"(FileWrite("JITMUL.HC",prod,StrLen(prod));ExeFile("JITMUL.HC");)");
  test.enter_setup("I64 *jp=JitProducts(I64 *);");
  test.enter_setup(R"("JIT products %d %d %d %d\n",jp[0],jp[1]==jp-2,jp[2]==jp+4,jp[3];)");
  test.wait_text("JIT products 64 1 1 16");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(prod,"asm {");)");
  labels();
  products();
  test.enter_setup(R"(CatPrint(prod,"}\n");)");
  test.enter_setup(R"(FileWrite("PRODUCT.HC",prod,StrLen(prod));)");
  test.enter_setup(R"("Product compile %d\n",Cmp("PRODUCT.HC",,"PRODUCT.BIN");)");
  test.wait_text("Product compile 0");
  const auto top=CaptureAOTModule(test,"PRODUCT.BIN","PRODUCT ",112,112);
  constexpr uint64_t fields[]={17,19,23,29,64,16,64,16};
  for (size_t i=0;i<std::size(fields);i++)
    Check(ReadLE(top,32+i*8,8)==fields[i],"PRODUCT.BIN label expression differs");
  constexpr uint8_t patches[]={20,2,0,0,0,0,48,0,0,0,40,0,0,0,0};
  Check(ReadLE(top,16,8)==96 &&
        std::equal(std::begin(patches),std::end(patches),top.begin()+96),
        "PRODUCT.BIN differs from the pinned absolute patch order");
  test.enter_setup(R"(U8 *pdata=Load("PRODUCT.BIN",LDF_SILENT)(U8 *)+sizeof(CBinFile);)");
  test.enter_setup(R"("First product %d\n",*(pdata+40)(I64 *)==pdata+16;)");
  test.wait_text("First product 1");
  test.enter_setup(R"("Second product %d\n",*(pdata+48)(I64 *)==pdata+64;)");
  test.wait_text("Second product 1");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(prod,"I64i InlineVal(){asm {JMP InlineDone\n");)");
  labels();
  products();
  test.enter_setup(R"(CatPrint(prod,"InlineDone:}\nreturn 37;}\n");)");
  test.enter_setup(R"(FileWrite("INMUL.HC",prod,StrLen(prod));)");
  test.enter_setup(R"("Inline product compile %d\n",Cmp("INMUL.HC",,"INMUL.BIN");)");
  test.wait_text("Inline product compile 0");
  const auto inlined=CaptureAOTModule(test,"INMUL.BIN","INMUL ",144,144);
  constexpr uint8_t inline_patches[]={
    20,2,0,0,0,0,46,0,0,0,54,0,0,0,
    16,0,0,0,0,'I','n','l','i','n','e','V','a','l',0,0
  };
  Check(ReadLE(inlined,16,8)==112 &&
        ReadLE(inlined,70,8)==72 && ReadLE(inlined,78,8)==24 &&
        ReadLE(inlined,86,8)==72 && ReadLE(inlined,94,8)==16 &&
        std::equal(std::begin(inline_patches),std::end(inline_patches),
                   inlined.begin()+112),
        "INMUL.BIN differs from the pinned inline values or patch order");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(prod,"asm {Sg0:\nDU64 17;\nSg1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(prod,"JitMinus::\nDU64 -Sg1;\nDU64 7-Sg1;}\n");)");
  test.enter_setup(R"(FileWrite("SIGN.HC",prod,StrLen(prod));ExeFile("SIGN.HC");)");
  test.enter_setup("U8 *jm=JitMinus(U8 *);");
  test.enter_setup(R"("JIT minus %d\n",*(jm)(I64 *)==jm-24;)");
  test.wait_text("JIT minus 1");
  test.enter_setup(R"("JIT subtraction %d\n",*(jm+8)(I64 *)==jm-17;)");
  test.wait_text("JIT subtraction 1");
  test.enter_setup(R"(StrCpy(prod,"asm {Alp0:\nDU64 17;\nAlp1:\nDU64 19;\n");)");
  test.enter_setup(R"(CatPrint(prod,"DU64 -Alp1;\nDU64 7-Alp1;}\n");)");
  test.enter_setup(R"(FileWrite("SIGN.HC",prod,StrLen(prod));)");
  test.enter_setup(R"("Sign compile %d\n",Cmp("SIGN.HC",,"SIGN.BIN");)");
  test.wait_text("Sign compile 0");
  const auto signs=CaptureAOTModule(test,"SIGN.BIN","SIGN ",80,80);
  constexpr uint8_t sign_patches[]={20,2,0,0,0,0,24,0,0,0,16,0,0,0,0};
  Check(ReadLE(signs,16,8)==64 &&
        ReadLE(signs,48,8)==uint64_t(-8) && ReadLE(signs,56,8)==uint64_t(-1) &&
        std::equal(std::begin(sign_patches),std::end(sign_patches),
                   signs.begin()+64),
        "SIGN.BIN differs from the pinned negative label values or patches");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(prod,"asm {DU8 0x11,0x22;\nByteLabel:\n");)");
  test.enter_setup(R"(CatPrint(prod,"DU8 0x33,0x44;\nDU8 ByteLabel;\n");)");
  test.enter_setup(R"(CatPrint(prod,"DU8 0x55,0x66,0x77;}\n");)");
  test.enter_setup(R"(FileWrite("BYTE.HC",prod,StrLen(prod));)");
  test.enter_setup(R"("Byte compile %d\n",Cmp("BYTE.HC",,"BYTE.BIN");)");
  test.wait_text("Byte compile 0");
  const auto byte=CaptureAOTModule(test,"BYTE.BIN","BYTE ",64,64);
  constexpr uint8_t byte_patch[]={20,1,0,0,0,0,4,0,0,0,0};
  Check(ReadLE(byte,16,8)==40 && ReadLE(byte,32,8)==0x7766550244332211 &&
        std::equal(std::begin(byte_patch),std::end(byte_patch),byte.begin()+40),
        "BYTE.BIN differs from the pinned byte value or absolute patch");
  test.enter_setup(R"(U8 *bdata=Load("BYTE.BIN",LDF_SILENT)(U8 *)+sizeof(CBinFile);)");
  test.enter_setup("U32i bsum=0x77665502+bdata(U32i);");
  test.enter_setup(R"("Byte relocation %d\n",*(bdata+4)(U32i *)==bsum;)");
  test.wait_text("Byte relocation 1");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(prod,"asm {DU8 0x11,0x22;\nByteTail:\n");)");
  test.enter_setup(R"(CatPrint(prod,"DU8 ByteTail;}\n");)");
  test.enter_setup(R"(FileWrite("TAIL.HC",prod,StrLen(prod));)");
  test.enter_setup(R"("Tail compile %d\n",Cmp("TAIL.HC",,"TAIL.BIN");)");
  test.wait_text("Tail compile 0");
  const auto tail=CaptureAOTModule(test,"TAIL.BIN","TAIL ",48,48);
  constexpr uint8_t tail_patch[]={20,1,0,0,0,0,2,0,0,0,0};
  Check(ReadLE(tail,16,8)==35 && ReadLE(tail,32,3)==0x022211 &&
        std::equal(std::begin(tail_patch),std::end(tail_patch),tail.begin()+35),
        "TAIL.BIN differs from the pinned payload or absolute patch");
  test.enter_setup("U8 *bt;U32i bw;");
  test.enter_setup(R"(bt=Load("TAIL.BIN",LDF_JUST_LOAD|LDF_SILENT)(U8 *);)");
  test.enter_setup("bt+=sizeof(CBinFile);bw=0x11402+bt(U32i);");
  test.enter_setup(R"("Tail byte %d\n",*(bt+2)(U32i *)==bw;)");
  test.wait_text("Tail byte 1");
  test.enter_setup(R"(bt=Load("TAIL.BIN",LDF_NO_ABSS|LDF_SILENT)(U8 *);)");
  test.enter_setup("bt+=sizeof(CBinFile);");
  test.enter_setup(R"("Tail no abss %d\n",*(bt+2)(U32i *)==0x11402;)");
  test.wait_text("Tail no abss 1");
  std::cout<<"Assembly label products matched TempleOS in JIT and AOT\n";
}

static void VerifyAsmLabelLayout(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *padbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("padbd->max_blk=511;BlkDevAdd(padbd,,0,1);Drv('B');");
  test.enter_setup("I64 aotsize;U8 *aotbin,*pad=CAlloc(512);");
  test.enter_setup(R"(StrCpy(pad,"asm {Pj0:\nDU8 0x31,0x32,0x33,0x34;\nPj1:\n");)");
  test.enter_setup(R"(CatPrint(pad,"DU8 (Pj1-Pj0) DUP (0x55);\nDU8 0x66;\n");)");
  test.enter_setup(R"(CatPrint(pad,"ALIGN (Pj1-Pj0)*2,Pj1-Pj0+0x40\n");)");
  test.enter_setup(R"(CatPrint(pad,"PadJit::\nDU8 0x77;\n}\n");)");
  test.enter_setup(R"(FileWrite("PADJIT.HC",pad,StrLen(pad));ExeFile("PADJIT.HC");)");
  test.enter_setup("U8 *pj=PadJit(U8 *)-16;");
  test.enter_setup(R"("JIT repeat %d\n",*(pj)(I64 *)==0x5555555534333231;)");
  test.wait_text("JIT repeat 1");
  test.enter_setup(R"("JIT pad %d\n",*(pj+8)(I64 *)==0x4444444444444466;)");
  test.wait_text("JIT pad 1");
  test.enter_setup(R"("JIT end %d\n",pj[16];)");
  test.wait_text("JIT end 119");

  test.vm.ResetDeadline(240s);
  test.enter_setup("DocClear(,1);");
  test.enter_setup(R"(StrCpy(pad,"asm {Pd0:\nDU8 0x31,0x32,0x33,0x34;\nPd1:\n");)");
  test.enter_setup(R"(CatPrint(pad,"DU8 (Pd1-Pd0) DUP (0x55);\nDU8 0x66;\n");)");
  test.enter_setup(R"(CatPrint(pad,"ALIGN (Pd1-Pd0)*4,Pd1-Pd0+0x40\n");)");
  test.enter_setup(R"(CatPrint(pad,"PadTail::\nDU8 0x77;\n}\n");)");
  test.enter_setup(R"(FileWrite("PAD.HC",pad,StrLen(pad));)");
  test.enter_setup(R"("Layout compile %d\n",Cmp("PAD.HC",,"PAD.BIN");)");
  test.wait_text("Layout compile 0");
  const auto bytes=CaptureAOTModule(test,"PAD.BIN","PAD ",64,64);
  constexpr uint8_t patch[]={16,16,0,0,0,'P','a','d','T','a','i','l',0,0};
  Check(ReadLE(bytes,2,1)==4 && ReadLE(bytes,16,8)==49 &&
        ReadLE(bytes,32,8)==0x5555555534333231 &&
        ReadLE(bytes,40,8)==0x4444444444444466 && bytes[48]==0x77 &&
        std::equal(std::begin(patch),std::end(patch),bytes.begin()+49),
        "PAD.BIN differs from the pinned layout or export");

  test.enter_setup(R"(StrCpy(pad,"asm {DU8 (PdForward-PdBase) DUP (0x55);\n");)");
  test.enter_setup(R"(CatPrint(pad,"PdBase:\nDU8 1;\nPdForward:\nDU8 2;}\n");)");
  test.enter_setup(R"(FileWrite("PADLATE.HC",pad,StrLen(pad));)");
  test.enter_setup(R"("Forward count %d\n",Cmp("PADLATE.HC",,"PADLATE.BIN");)");
  test.wait_text("Forward count 1");
  test.enter_setup(R"(StrCpy(pad,"asm {DU64 2 DUP(DupAhead);\n");)");
  test.enter_setup(R"(CatPrint(pad,"DupAhead:\nDU64 37;}\n");)");
  test.enter_setup(R"(FileWrite("PADVALUE.HC",pad,StrLen(pad));)");
  test.enter_setup(R"("Forward value %d\n",Cmp("PADVALUE.HC",,"PADVALUE.BIN");)");
  test.wait_text("Forward value 1");
  std::cout<<"Label expressions in DUP and ALIGN matched TempleOS\n";
}
