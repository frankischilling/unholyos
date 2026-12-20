#pragma once

static void VerifyAdamClassRecords(CMonitor &vm, uint64_t class_table,
                                   uint64_t code_heap, uint64_t data_heap,
                                   const CTestHeap &code, const CTestHeap &data,
                                   uint64_t inherited_table, uint64_t cmp_address)
{
  auto contains = [](const BlockRanges &ranges, uint64_t address,
                     uint64_t bytes) {
    return std::any_of(ranges.begin(), ranges.end(), [&](const auto &range) {
      return address >= range.first && address <= range.second &&
             bytes <= range.second - address;
    });
  };
  auto allocation = [&](uint64_t address, uint64_t bytes, uint64_t owner,
                        const BlockRanges &ranges) {
    const auto size = CompilerAllocationSize(bytes);
    Check(address >= 16 && contains(ranges, address - 16, size) &&
              ReadPhysical<2>(vm, address - 16) ==
                  std::array<uint64_t, 2>{owner, size},
          "Startup class metadata has the wrong allocation or owner");
  };
  auto table_header = [&](uint64_t address) {
    allocation(address, 32, data_heap, data.ranges);
    const auto header = ReadPhysical<4>(vm, address);
    Check(header[1] == 1023 && !header[2], "Invalid startup class hash table");
    allocation(header[3], 1024 * 8, data_heap, data.ranges);
    return header;
  };
  const auto classes = table_header(class_table);
  Check(classes[0] == inherited_table,
        "Startup class table inherited the wrong symbols");
  const auto cmp = ReadPhysical<17>(vm, cmp_address);
  Check(ReadPhysical<1>(vm, inherited_table)[0] == cmp[0],
        "Adam cannot reach the compiler dictionary through the kernel table");
  const auto dictionary = table_header(cmp[0]);
  std::map<std::string, uint64_t> internal;
  constexpr std::string_view nonpublic[]{"U16", "I16", "U32", "I32", "U64", "I64",
                                        "CAOTHeapGlblRef", "CAOTHeapGlbl", "CFind",
                                        "CAOTBinBlk", "CAsmNum", "CAsmNum2", "CAsmIns",
                                        "CAsmArg", "CAsmUnresolvedRef",
                                        "CAOTImportExport", "CAOTAbsAddr", "CAOT", "CAOTCtrl", "CExternUsage",
                                        "CLexFile", "CLexHashTableContext", "CFPU",
                                        "CPrsStk", "CCodeMisc", "CAbsCntsI64",
                                        "CAsmUndefHash", "CStreamBlk", "CCodeCtrl",
                                        "CTaskDying", "CFAT32FileInfoSect", "CFAT32DirEntry",
                                        "CFAT32DirEntryLong", "CSndData", "CSoundEffectFrame",
                                        "CPatchTableAbsAddr", "CAP16BitInit", "CATAPITrack",
                                        "CInst","CUAsmGlbls","CICType","CICArg","CICTreeLinks",
                                        "CIntermediateCodeBase","CIntermediateCode",
                                        "CIntermediateStruct","COptReg","CWho","CCPURep","CPlannedDrv",
                                        "CFMUncollapsedLst","CMacroTmp","CElTorito",
                                        "CEdFindText","CEdLineGoTo","CKeyDevEntry","CKeyDevGlbls",
                                        "CEdFileLink","CEdFileAnchorLink","CEdFileFindLink",
                                        "CEdFileLineLink","CEdManPageLink","CEdAddrLink",
                                        "CEdPlaceAnchor","CEdBibleLink","CEdDefLink","CEdProject",
                                        "CEdPageSetting1","CEdPageSetting2","CEdText","CEdSong",
                                        "CEdHtmlCode","CEdMacroMenu","CEdBttn","CEdCursorMovement",
                                        "CEdDataNum","CEdDataStr","CEdCheckBox","CEdLst","CEdHexEd",
                                        "CEdBin","CEdTree","CEdMacroSprite","CEdMenuSprite"};
  constexpr std::string_view records[]{"Complex",
                                       "COrder2D3",
                                       "CMass",
                                       "CSpring",
                                       "CMathODE",
                                       "CCntsGlbls",
                                       "CRAXRBCRCXRDX",
                                       "CHash",
                                       "CHashGeneric",
                                       "CHashOpcode",
                                       "CHashReg",
                                       "CDbgInfo",
                                       "CHashSrcSym",
                                       "CHashExport",
                                       "CHashImport",
                                       "CHashDefineStr",
                                       "CHashTable",
                                       "CArrayDim",
                                       "CMemberLstMeta",
                                       "CMemberLst",
                                       "CHashClass",
                                       "CHashFun",
                                       "CHashGlblVar",
                                       "CMemE820",
                                       "CPCIDev",
                                       "CMemRange",
                                       "CDevGlbls",
                                       "CJob",
                                       "CJobCtrl",
                                       "CDoc",
                                       "CDolDocGlbls",
                                       "CDocSettings",
                                       "CDocEntryBase",
                                       "CDocEntry",
                                       "CDocBin",
                                       "CDocUndo",
                                       "CEdFileName",
                                       "CInsReg",
                                       "CProgress",
                                       "CQue",
                                       "CFifoU8",
                                       "CFifoI64",
                                       "CDate",
                                       "CDateStruct",
                                       "CBinFile",
                                       "CKernel",
                                       "CDirEntry",
                                       "CDirContext",
                                       "CDrv",
                                       "CFreeLst",
                                       "CBlkDev",
                                       "CFile",
                                       "CBlkDevGlbls",
                                       "CCacheBlk",
                                       "CMBRPrt",
                                       "CMasterBoot",
                                       "CRedSeaBoot",
                                       "CFAT32Boot",
                                       "CATARep",
                                       "CPalindromeU16",
                                       "CPalindromeU32",
                                       "CISODirEntry",
                                       "CISOPriDesc",
                                       "CExcept",
                                       "CMemUnused",
                                       "CMemUsed",
                                       "CMemBlk",
                                       "CBlkPool",
                                       "CHeapCtrl",
                                       "CSysFixedArea",
                                       "CTaskStk",
                                       "CFunSegCache",
                                       "CMPCrash",
                                       "CDbgGlbls",
                                       "CBpt",
                                       "CSema",
                                       "CKbdStateGlbls",
                                       "CHashAC",
                                       "CAutoCompleteGlbls",
                                       "CAutoCompleteDictGlbls",
                                       "CTextGlbls",
                                       "CD2I64",
                                       "CD3I64",
                                       "CD2",
                                       "CD3",
                                       "CMsStateGlbls",
                                       "CMsHardStateGlbls",
                                       "CGridGlbls",
                                       "CBGR24",
                                       "CBGR48",
                                       "CFileBMP",
                                       "CColorROPU16",
                                       "CColorROPU32",
                                       "CD3I32",
                                       "CD2I32",
                                       "CQueD3I32",
                                       "CQueVectU8",
                                       "CGrSym",
                                       "CDC",
                                       "CWinMgrTimingGlbls",
                                       "CWinMgrGlbls",
                                       "CMeshTri",
                                       "CSpriteBase",
                                       "CSpriteColor",
                                       "CSpriteDitherColor",
                                       "CSpriteT",
                                       "CSpritePt",
                                       "CSpritePtRad",
                                       "CSpritePtPt",
                                       "CSpritePtPtAng",
                                       "CSpritePtWH",
                                       "CSpritePtWHU8s",
                                       "CSpritePtWHAng",
                                       "CSpritePtWHAngSides",
                                       "CSpriteNumU8s",
                                       "CSpriteNumPtU8s",
                                       "CSpritePtStr",
                                       "CSpriteMeshU8s",
                                       "CSpritePtMeshU8s",
                                       "CSprite",
                                       "CAUData",
                                       "CScrnCastGlbls",
                                       "CMusicGlbls",
                                       "CSndWaveCtrl",
                                       "CGodGlbls",
                                       "CMakeSongSettings",
                                       "CTaskSettings",
                                       "CMenuEntry",
                                       "CMenu",
                                       "CCtrl",
                                       "CWinScroll",
                                       "CViewAngles",
                                       "CTransformForm",
                                       "CCtrlBttnState",
                                       "CTemplateCSSlider",
                                       "CTemplateCS",
                                       "CArcCompress",
                                       "CArcEntry",
                                       "CArcCtrl",
                                       "CCPU",
                                       "CTSS",
                                       "CGDTEntry",
                                       "CGDT",
                                       "CSysLimitBase",
                                       "CCmpGlbls",
                                       "CCmpCtrl",
                                       "CTask"};
  constexpr size_t class_count = std::size(compiler_internal_types) +
                                 std::size(nonpublic) + std::size(records);
  static_assert(class_count == 248);
  std::map<std::string, uint32_t> expected;
  for (const auto &type : compiler_internal_types)
    expected.emplace(type.name, 0x20);
  for (auto name : nonpublic)
    expected.emplace(name, 0x10);
  for (auto name : records)
    expected.emplace(name, 0x01000010);
  const std::regex declaration(R"(^(?:public\s+)?(?:[IU]\d+i?\s+)?(?:class|union)\s+(\w+))");
  std::ifstream header("Linux/Fixtures/DocLinkSources/Kernel/KernelA.HH");
  std::set<std::string> declared;
  std::smatch match;
  for (std::string line;std::getline(header,line);)
    if (std::regex_search(line,match,declaration)) {
      auto name=match[1].str();
      Check(expected.contains(name),("Missing KernelA.HH type "+name).c_str());
      declared.insert(name);
    }
  // Both branches of the heap debug switch declare CMemUsed and CMemUnused.
  Check(header.eof() && declared.size()==164,"Incomplete KernelA.HH class and union inventory");
  std::set<uint64_t> seen;
  const auto entry_limit=(code.used+data.used)/CompilerAllocationSize(24);
  uint64_t used = 0;
  for (uint64_t offset = 0; offset < 2048; offset += 64) {
    const bool shared = offset >= 1024;
    const auto bucket = offset & 1023;
    const auto &table = shared ? dictionary : classes;
    const auto entries = ReadPhysical<64>(vm, table[3] + bucket * 8);
    for (size_t i = 0; i < entries.size(); ++i)
      for (auto address = entries[i]; address;) {
        Check(seen.size() < entry_limit && seen.insert(address).second &&
                  (contains(code.ranges, address, 24) ||
                   contains(data.ranges, address, 24)),
              "Invalid or repeated startup class hash entry");
        const auto entry = ReadPhysical<3>(vm, address);
        const auto type = uint32_t(entry[2]);
        if ((type & 0x1FFFF) == 0x10 || (type & 0x1FFFF) == 0x20) {
          Check(shared == (type == 0x20), "Startup type in the wrong dictionary");
          allocation(address, 5 * 128, code_heap, code.ranges);
          Check(entry[1] >= 16 && contains(data.ranges, entry[1] - 16, 16),
                "Startup class name is outside its data heap");
          const auto name_header = ReadPhysical<2>(vm, entry[1] - 16);
          Check(name_header[0] == data_heap && name_header[1] >= 24 &&
                    name_header[1] <= 64 && !(name_header[1] & 7) &&
                    contains(data.ranges, entry[1] - 16, name_header[1]),
                "Invalid startup class name allocation");
          std::string name;
          bool ended = false;
          for (uint64_t offset = 0; offset < name_header[1] - 16 && !ended;
               offset += 8) {
            auto word = ReadPhysical<1>(vm, entry[1] + offset)[0];
            for (unsigned byte = 0; byte < 8; ++byte, word >>= 8) {
              if (!(word & 255)) {
                ended = true;
                break;
              }
              name.push_back(char(word));
            }
          }
          const auto found = expected.find(name);
          Check(ended && found != expected.end() && found->second == type &&
                    CompilerAllocationSize(name.size() + 1) == name_header[1],
                ("Unexpected, duplicated or mistyped startup class " + name).c_str());
          uint64_t hash = 0;
          for (unsigned char ch : name)
            hash = std::rotl(hash, 1) + ch;
          hash += (hash >> 16) + ((hash >> 15) & 1);
          Check((hash & 1023) == bucket + i,
                "Startup class is in the wrong hash bucket");
          const auto block = ReadPhysical<80>(vm, address);
          if (shared) {
            internal.emplace(name, address);
            for (const auto &record : compiler_internal_types)
              if (name == record.name)
                Check(block[8] == record.size && uint8_t(block[10] >> 40) == record.type,
                      "Wrong internal type size or raw type");
          }
          if (name == "CPlannedDrv")
            Check(block[8] == 25, "Wrong partition plan size");
          if (name == "CWho" || name == "CCPURep")
            Check(block[8] == (name == "CWho" ? 16 : 26),
                  "Startup report record has the wrong size");
          if (name == "CGDTEntry" || name == "CGDT")
            Check(block[8] == (name == "CGDTEntry" ? sizeof(CGDTEntry) : sizeof(CGDT)),
                  "Startup GDT record has the wrong size");
          if (name == "CFPU" || name == "CSysFixedArea")
            Check(block[8] == (name == "CFPU" ? sizeof(CFPU) : sizeof(CSysFixedArea)),
                  "Startup fixed-area record has the wrong size");
          if (name == "CD2I32")
            Check(block[8] == sizeof(CD2I32), "Startup CD2I32 record has the wrong size");
          if (name == "CD2I64" || name == "CD2")
            Check(block[8] == 16, "Startup two-dimensional point record has the wrong size");
          if (name == "CQueD3I32")
            Check(block[8] == 28, "Startup point queue has the wrong size");
          if (name == "CQueVectU8")
            Check(block[8] == 552, "Startup byte vector has the wrong size");
          if (name == "CCmpCtrl" || name == "CLexFile" || name == "CLexHashTableContext")
            Check(block[8] == (name == "CCmpCtrl" ? 472 : name == "CLexFile" ? 80 : 72),
                  "Startup lexer record has the wrong size");
          if (name == "CRAXRBCRCXRDX")
            Check(block[8] == 32, "Startup CPUID record has the wrong size");
          if (name == "CHashExport" || name == "CHashImport")
            Check(block[8] == (name == "CHashExport" ? 72 : 80),
                  "Startup module hash record has the wrong size");
          if (name == "COrder2D3")
            Check(block[8] == 48, "Startup ODE state has the wrong size");
          if (name == "CMass")
            Check(block[8] == 104, "Startup ODE mass has the wrong size");
          if (name == "CSpring")
            Check(block[8] == 80, "Startup ODE spring has the wrong size");
          if (name == "CMathODE")
            Check(block[8] == 368, "Startup ODE record has the wrong size");
          if (name == "CProgress")
            Check(block[8] == 80, "Startup CProgress record has the wrong size");
          if (name == "CHashAC" || name == "CAutoCompleteGlbls")
            Check(block[8] == (name == "CHashAC" ? 32 : 232),
                  "Startup AutoComplete record has the wrong size");
          if (name == "CCmpGlbls")
            Check(block[8] == 536, "Startup CCmpGlbls record has the wrong size");
          if (name=="CPrsStk" || name=="CCodeMisc" || name=="CCodeCtrl")
            Check(block[8]==(name=="CPrsStk"?4096:name=="CCodeMisc"?88:48),
                  "Startup parser record has the wrong size");
          if (name=="CAOTBinBlk" || name=="CAOT" || name=="CAOTCtrl")
            Check(block[8]==(name=="CAOTBinBlk"?65544:name=="CAOT"?104:329),
                  "Startup AOT record has the wrong size");
          if (name=="CAOTImportExport" || name=="CAOTAbsAddr")
            Check(block[8]==(name=="CAOTImportExport"?64:24),
                  "Startup AOT relocation record has the wrong size");
          if (name=="CAsmNum2" || name=="CAsmIns")
            Check(block[8]==(name=="CAsmNum2"?57:170),
                  "Startup assembler instruction record has the wrong size");
          if (name=="CAsmNum" || name=="CAsmArg" || name=="CAsmUnresolvedRef")
            Check(block[8]==(name=="CAsmNum"?40:name=="CAsmArg"?104:74),
                  "Startup assembler operand record has the wrong size");
          if (name=="CAbsCntsI64" || name=="CAsmUndefHash" || name=="CStreamBlk")
            Check(block[8]==(name=="CAbsCntsI64"?8:name=="CAsmUndefHash"?16:24),
                  "Startup compiler context record has the wrong size");
          if (name=="CIntermediateStruct" || name=="COptReg" || name=="CExternUsage")
            Check(block[8]==16,"Startup compiler descriptor has the wrong size");
          if (name=="CUAsmGlbls" || name=="CInst" || name=="CHashReg" || name=="CHashOpcode")
            Check(block[8]==(name=="CUAsmGlbls"?56:name=="CInst"?16:name=="CHashReg"?26:48),
                  "Startup assembler record has the wrong size");
          if (name == "CCtrlBttnState")
            Check(block[8] == 40, "Startup button state has the wrong size");
          if (name == "CTemplateCSSlider" || name == "CTemplateCS")
            Check(block[8] == (name == "CTemplateCSSlider" ? 32 : 56),
                  "Startup slider template record has the wrong size");
          if (name == "CTransformForm")
            Check(block[8] == 72, "Startup transform form has the wrong size");
          if (name == "CArcCompress")
            Check(block[8] == 17, "Startup archive header has the wrong size");
          if (name == "CFileBMP" || name == "CBGR24")
            Check(block[8] == (name == "CFileBMP" ? 118 : 4),
                  "Startup bitmap record has the wrong size");
          if (name == "CArcEntry")
            Check(block[8] == 16, "Startup archive entry has the wrong size");
          if (name == "CArcCtrl")
            Check(block[8] == 98456, "Startup archive control has the wrong size");
          if (name == "CMBRPrt")
            Check(block[8] == 16, "Startup partition entry has the wrong size");
          if (name == "CMasterBoot")
            Check(block[8] == 512, "Startup MBR record has the wrong size");
          if (name == "CATARep")
            Check(block[8] == 56, "Startup ATA report record has the wrong size");
          if (name == "CPalindromeU16")
            Check(block[8] == 4, "Startup ISO16 record has the wrong size");
          if (name == "CPalindromeU32")
            Check(block[8] == 8, "Startup ISO32 record has the wrong size");
          if (name == "CISODirEntry")
            Check(block[8] == 34, "Startup ISO directory entry has the wrong size");
          if (name == "CISOPriDesc")
            Check(block[8] == 2044, "Startup ISO volume descriptor has the wrong size");
          if (name == "CMemE820")
            Check(block[8] == 20, "Startup E820 record has the wrong size");
          if (name == "CDocEntryBase")
            Check(block[8] == 88, "Startup CDocEntryBase record has the wrong size");
          if (name == "CDocSettings")
            Check(block[8] == 24, "Startup CDocSettings record has the wrong size");
          if (name == "CEdFindText")
            Check(block[8] == 304, "Startup find form has the wrong size");
          if (name == "CElTorito")
            Check(block[8]==64 && uint32_t(block[2])==HTT_CLASS &&
                      block[3] && ReadGuestName(vm,block[3])=="FL:::/Adam/Opt/Boot/DskISORedSea.HC,15" &&
                      block[4] && ReadGuestName(vm,block[4])=="File/CD DVD",
                  "Invalid El Torito catalog declaration");
          if (name == "CMacroTmp")
            Check(block[8]==168 && uint32_t(block[2])==HTT_CLASS &&
                      block[3] && ReadGuestName(vm,block[3])==
                        "FL:::/Doc/Source/Adam/DolDoc/DocMacro.HC.Z,29" &&
                      block[4] && ReadGuestName(vm,block[4])=="DolDoc/Misc",
                  "Invalid macro record declaration");
          if (name == "CFind")
            Check(block[8]==436 && uint32_t(block[2])==HTT_CLASS &&
                      block[3] && ReadGuestName(vm,block[3])=="FL:::/Adam/Opt/Utils/Find.HC,198" &&
                      block[4] && ReadGuestName(vm,block[4])=="Cmd Line (Typically)",
                  "Invalid file search form declaration");
          if (name == "CEdLineGoTo")
            Check(block[8] == 8, "Startup line form has the wrong size");
          if (name == "CDocUndo")
            Check(block[8] == 48, "Startup undo record has the wrong size");
          if (name == "CDbgInfo")
            Check(block[8] == 12, "Startup CDbgInfo record has the wrong size");
          if (name == "CTaskStk")
            Check(block[8] == sizeof(CTaskStk),
                  "Startup CTaskStk record has the wrong size");
          if (name == "CFunSegCache")
            Check(block[8] == sizeof(CFunSegCache),
                  "Startup CFunSegCache record has the wrong size");
          if (name == "CMPCrash")
            Check(block[8] == sizeof(CMPCrash),
                  "Startup CMPCrash record has the wrong size");
          if (name == "CDbgGlbls")
            Check(block[8] == sizeof(CDbgGlbls),
                  "Startup CDbgGlbls record has the wrong size");
          if (name == "CBpt")
            Check(block[8] == sizeof(CBpt), "Startup CBpt record has the wrong size");
          if (name == "CSema")
            Check(block[8] == sizeof(CSema), "Startup CSema record has the wrong size");
          if (name == "CPCIDev")
            Check(block[8] == sizeof(CPCIDev), "Startup CPCIDev record has the wrong size");
          if (name == "CMemRange")
            Check(block[8] == sizeof(CMemRange), "Startup CMemRange record has the wrong size");
          if (name == "CDevGlbls")
            Check(block[8] == sizeof(CDevGlbls), "Startup CDevGlbls record has the wrong size");
          if (name == "CSndData" || name == "CAUData" || name == "CScrnCastGlbls")
            Check(block[8] == (name=="CSndData" ? 25 : name=="CAUData" ? 9 : 68),
                  "Startup sound capture record has the wrong size");
          if (name == "CSoundEffectFrame")
            Check(block[8] == 14,
                  "Startup CSoundEffectFrame record has the wrong size");
          if (name == "CSndWaveCtrl")
            Check(block[8] == 72,
                  "Startup CSndWaveCtrl record has the wrong size");
          if (name == "CGodGlbls")
            Check(block[8] == 65, "Startup CGodGlbls record has the wrong size");
          if (name == "CMakeSongSettings")
            Check(block[8] == 26, "Startup song settings record has the wrong size");
          if (name == "CMeshTri")
            Check(block[8] == 16, "Startup mesh triangle has the wrong size");
          if (name == "CSpriteBase")
            Check(block[8] == 1, "Startup sprite base has the wrong size");
          if (name == "CSpritePt" || name == "CSpritePtStr")
            Check(block[8] == 9, "Startup sprite point has the wrong size");
          if (name == "CSpriteMeshU8s")
            Check(block[8] == 9, "Startup mesh header has the wrong size");
          if (name == "CSpritePtMeshU8s")
            Check(block[8] == 21, "Startup shiftable mesh header has the wrong size");
          Check(((block[10] >> 32) & 255) == 0,
                "Startup class base has pointer stars");
          for (uint64_t stars = 1; stars <= 4; ++stars) {
            std::array<uint64_t, 16> companion{};
            companion[2] = 0x10;
            companion[8] = 8;
            companion[10] = (stars << 32) | (10ULL << 40);
            Check(std::equal(companion.begin(), companion.end(),
                             block.begin() + stars * 16),
                  "Startup class pointer companion differs");
          }
          expected.erase(found);
          used += CompilerAllocationSize(5 * 128);
        }
        address = entry[0];
      }
  }
  std::array<uint64_t, 16> indexed{};
  for (const auto &record : compiler_internal_types)
    indexed[record.type] = internal.at(record.name);
  Check(std::equal(indexed.begin(), indexed.end(), cmp.begin() + 1),
        "Compiler type pointers differ from the shared dictionary");
  Check(expected.empty() && used == class_count * 656,
        "Adam class usage differs from its owned class records");
  std::cout << "Verified Adam startup class records " << class_count
            << ", code heap bytes " << used << ", KernelA.HH names " << declared.size() << '\n';
}
