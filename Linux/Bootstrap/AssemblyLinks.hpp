#pragma once

#include "RedSeaMedia.hpp"
#include <sstream>

// Derive the expected editor positions from the sources on the DVD,
// independently of the host indexer and the generated Symbols.TXT.
struct CAssemblyLinks
{
  struct CSite
  {
    std::string file;
    unsigned line;
    std::string label;
  };
  std::map<std::string,CSite> sites;
  std::map<std::string,CSite> adam_calls;
  std::set<std::string> bodies;

  explicit CAssemblyLinks(const RedSeaMedia::CFiles &dvd)
  {
    std::map<std::string,CSite> offsets;
    std::set<std::string> repeated;
    std::set<std::string> labels{
        "END_RSI_TASK","RESTORE_RSI_TASK","RESTORE_RSI_TASK2","AP_32BIT_INIT",
        "KCfgMain","KCfgState","COREAP_START","SET_SEG_BASE","SYS_GDT_END","SYS_DVD_COMPILE_TIME",
        "SYS_DVD_BOOT_SRC","SYS_DVD_BOOT_BLK","CORE0_EFI_INIT","kcfg_text_mode",
        "HC_JOIN_1","DocLineReadHC","DocLineWriteHC","DCScale","TextLenClip","Mat4x4ScaleFactor","UAsmWarn16",
        "CompilerImport","CompilerImportMissing","GrScaleFixed","MeshStatus","SpriteEditorServiceTable","SCRNCAST_CDATE_FREQ",
        "ScrnCastCDateDelta","half","noise_divisor","progress_bars_reg_tf","semitones_per_octave","tau","two_pi",
        "BHD_ERROR","BHD_GET_RIP","BHD_LOADING","BHD_PRINT","BMHD_GET_RIP",
        "BMHD_OLD_CS_RIP","BMHD2_GETCHAR","BMHD2_OLD_CS_RIP","BMHD2_PAGE"};
    for (const std::string prefix:{"BHD_","BMHD_","BMHD2_"})
      for (const char *field:{"BIOS_DRV_NUM","DAP","DAP_BLK_HI","DAP_BLK_LO","DAP_BUF","HISTART"})
        labels.insert(prefix+field);
    const std::set<std::string> constants{
        "BDVD_DIRECT","BDVD_LAST","BDVD_TAIL","BHD_MAX_SECTORS","DEV_UNCACHED_ALIAS","HC_BP",
        "HC_LAST_UM","HC_MEM_TASK","HC_NEXT_UM","HC_SIGNATURE","LARGE_PAGE_SIZE",
        "MEM_E820_SIZE","PAGE_TABLE_SIZE","POINT_FLAGS",
        "SYS_FIXED_ADAM","SYS_FIXED_ADAM_HC","SYS_FIXED_AREA_SIZE","SYS_FIXED_BOOT_CPU",
        "SYS_FIXED_CODE_BP","SYS_FIXED_GR_TEXT_CELLS","SYS_FIXED_GR_TEXT_ROWS",
        "SYS_KERNEL_BASE","SYS_KERNEL_SEG","SYS_RAM_BOOT_OFFSET","SYS_RAM_BOOT_SIGNATURE"};
    for (const auto &[path,packed]:dvd) {
      const auto file=RedSeaMedia::SourceName(path);
      const bool plain=file=="Adam/DolDoc/DocPlainFlags.UCPP";
      if (!plain && !file.ends_with(".asm") && file!="Kernel/KernelA.inc" && file!="Kernel/KCfg.inc")
        continue;
      const auto bytes=RedSeaMedia::Expand(path,packed);
      std::istringstream input(std::string(bytes.begin(),bytes.end()));
      std::string row;
      for (unsigned line=1;std::getline(input,row);line++) {
        if (row.ends_with('\r'))
          row.pop_back();
        if (file.starts_with("Adam/") &&
            (row.starts_with("HOLYC_CPP") || row.starts_with("HOLYC_COMMAND") ||
             row.starts_with("MESH_ENTRY"))) {
          std::istringstream fields(row);
          std::string macro,wrapper,body;
          fields>>macro;
          if ((macro=="HOLYC_CPP" || macro=="HOLYC_COMMAND" || macro=="MESH_ENTRY") &&
              std::getline(fields>>std::ws,wrapper,',') &&
              std::getline(fields>>std::ws,body,',') && !body.empty() &&
              wrapper==body+(macro=="MESH_ENTRY"?"GuestHC":"HC"))
            adam_calls.emplace(body,CSite{file,line,wrapper});
        }
        if (plain) {
          if (row.starts_with("extern \"C\" bool PrsDollarCmdLinked("))
            sites.emplace("PrsDollarCmdLinked",CSite{file,line,row});
          continue;
        }
        if (row.starts_with("%define ")) {
          std::istringstream fields(row);
          std::string directive,name,value;
          if (fields>>directive>>name>>value &&
              (constants.contains(name) || name.starts_with("KCFG_") || name.starts_with("STK_") ||
               name.starts_with("GDT_") || name.starts_with("BP_") || name.starts_with("MB_") ||
               (name.size()>1 && name[0]=='C' && name[1]>='A' && name[1]<='Z' &&
                !name.starts_with("CTRL_")))) {
            if (!offsets.emplace(name,CSite{file,line,row}).second)
              repeated.insert(name);
          }
        }
        const auto colon=row.find(':');
        if (colon!=row.npos && labels.contains(row.substr(0,colon)))
          sites.emplace(row.substr(0,colon),CSite{file,line,row});
        if (row.starts_with("HOLYC_CPP GrPeekWindowHC,"))
          sites.emplace("GrPeekWindowHC",CSite{file,line,row});
        if (row.starts_with("AMATH_INVERSE SndWaveASinHC,"))
          sites.emplace("SndWaveASinHC",CSite{file,line,row});
        if (row.starts_with("GR_TEXT_BASE EQU "))
          sites.emplace("GR_TEXT_BASE",CSite{file,line,row});
        if (file=="Kernel/KernelA.inc") {
          std::istringstream command(row);
          std::string macro,name;
          if (command>>macro && (macro=="HC_COMMAND_ENTRY" || macro=="HC_PRINT_ENTRY") &&
              std::getline(command>>std::ws,name,','))
            sites.emplace(name,CSite{file,line,row});
          for (const std::string prefix:{"HC_ENTRY_","HC_RETURN_","HC_RETURN_U8_"})
            if (row==prefix+"%+%%argc:")
              for (unsigned argc=0;argc<=12;argc++)
                sites.emplace(prefix+std::to_string(argc),CSite{file,line,row});
          continue;
        }
        if (row.find("_IMPORT")==row.npos)
          continue;
        std::istringstream fields(row);
        std::string macro,name;
        if (!(fields>>macro) || (macro!="SPRITE_DRAW_IMPORT" && macro!="COMPILER_IMPORT"))
          continue;
        std::getline(fields>>std::ws,name,',');
        // These adapters take native arguments. Their C++ bodies
        // have a separate GuestCpp name and receive the HolyC frame.
        if (name=="PopUpPickLstCpp" || name=="PopUpPickDefineSubCpp" ||
            name=="PopUpGetStrCpp" || name=="PopUpGetI64Cpp" ||
            name=="DocSpriteCpp" || name=="SpriteCpp") {
          sites.emplace(name,CSite{file,line,row});
          continue;
        }
        // These imports share the exact spelling of a C++ definition.
        if (name.ends_with("Cpp") || name=="MakeAdam" || name=="MakeHome" ||
            name=="DocDump" || name=="ExeCmdLineRun" || name=="PrsDollarCmdLinked")
          bodies.insert(name);
        else
          sites.emplace(name,CSite{file,line,name});
      }
    }
    RedSeaMedia::Require(bodies.size()==26 && bodies.contains("DocScanLineCpp") &&
                         !bodies.contains("ClusNumNextCpp") && !bodies.contains("ClusReadCpp") &&
                         !bodies.contains("ClusWriteCpp") &&
                         bodies.contains("DocBottomCpp") && !bodies.contains("DocGetKeyCpp"),
                         "Unexpected C++ import set with "+std::to_string(bodies.size())+" bodies");
    RedSeaMedia::Require(sites.size()==195+labels.size()+3 && !sites.contains("DocGetExit") &&
                         sites.contains("WizDocForm") && !sites.contains("WizPopUpColor") &&
                         !sites.contains("WizPopUpOk") &&
                         sites.contains("HC_COMMAND_5") && sites.contains("HC_COMMAND_6") &&
                         sites.contains("HC_PRINT_1") && sites.contains("HC_PRINT_2") &&
                         sites.contains("HC_JOIN_1") &&
                         !sites.contains("DumpView") && !sites.contains("DumpFileRead") &&
                         !sites.contains("DumpBlkRead") && !sites.contains("DumpBlkWrite") &&
                         !sites.contains("DocLineTop") &&
                         sites.contains("KExePrintHC") && sites.contains("CompilerImport") &&
                         sites.contains("KCopyHC") && sites.contains("KMoveHC") &&
                         sites.contains("KScrnCastCDateDelta") && sites.contains("ScrnCastCDateDelta") &&
                         sites.contains("KKeyMapCtrlAltFamilyHC") && sites.contains("KKeyMapFamilyHC") &&
                         sites.contains("KCfgLet2Let") && sites.contains("KCfgMount2") &&
                         sites.contains("KCfgStrNew") && sites.contains("BootInsLoad") &&
                         sites.contains("DVDOpen") && sites.contains("PrsDollarCmdLinked"),
                         "Unexpected assembly import, label or frame count "+std::to_string(sites.size()));
    // A field such as CDC_WIDTH is defined in several assembly files.
    // An unqualified name must not pick a file by directory order.
    for (const auto &name:repeated)
      offsets.erase(name);
    for (const auto &name:constants)
      RedSeaMedia::Require(offsets.contains(name),"Missing assembly constant "+name);
    RedSeaMedia::Require(offsets.contains("CTask_WIN_LEFT") && offsets.contains("CArcCtrl_HASH") &&
                         offsets.contains("KCFG_DONT_PROBE") && repeated.contains("CDC_WIDTH"),
                         "Missing assembly offsets or kernel defaults");
    sites.merge(offsets);
  }

  void CheckCallers(const auto &destination,const auto &check) const
  {
    for (const auto &name:bodies) {
      const auto target=destination(name);
      RedSeaMedia::Require(target.find(".UCPP,")!=target.npos,"Import hid the body of "+name);
      check(target,name+"(");
    }
    check(destination("KExePrintHC"),"COMPILER_IMPORT KExePrintHC,272");
    check(destination("KCopyHC"),"COMPILER_IMPORT KCopyHC,280");
    check(destination("KMoveHC"),"COMPILER_IMPORT KMoveHC,288");
    check(destination("KScrnCastCDateDelta"),"COMPILER_IMPORT KScrnCastCDateDelta,296");
    check(destination("ScrnCastCDateDelta"),"ScrnCastCDateDelta:");
    check(destination("KKeyMapCtrlAltFamilyHC"),"COMPILER_IMPORT KKeyMapCtrlAltFamilyHC,304");
    check(destination("KKeyMapFamilyHC"),"COMPILER_IMPORT KKeyMapFamilyHC,312");
    for (const std::string name:{"KeyMapKeyMStrPrint","KeyMapKeyPrint","KeyMapCtrlAltFamily",
                                 "KeyMapFamily2","KeyMapFamily","KeyMap","TipOfDay","SettingsPush",
                                 "SettingsPop","SPutChar","OutStr","MPrintQ","MPrintq",
                                 "Char2KeyName","ScanCode2KeyName"})
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,");
    for (const std::string name:{"DocRst","DocNew","DocDel","DocTop","DocRemSoftNewLines",
                                 "DocInsDoc","DocEntryCopy","DocInsEntry","DocBinDel","DocUndoDel",
                                 "DocBinsValidate","DocRead","DocLoad","DocSave","Doc2PlainText",
                                 "DocSplitTag","DocWordWrapAdd","DocUndoRestore",
                                 "DocGoToLine","DocCenter"})
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,");
    for (const std::string name:{"EdInsLink","EdInsColor","EdInsPageSetting","EdInsText",
                                 "EdInsSong","EdInsHtml","EdInsMacroMenu","EdInsBttn",
                                 "EdInsCursorMovement","EdInsData","EdInsCheckBox","EdInsLst",
                                 "EdInsHexEd","EdInsBin","EdInsTree","EdInsWidgetWiz","EdSprite"}) {
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"Cpp,");
      check(destination(name),name+"Cpp(");
    }
    for (const std::string name:{"PopUpPickLst","PopUpPickDefineSub","PopUpGetStr","PopUpGetI64"}) {
      check(destination(name+"Cpp"),"SPRITE_DRAW_IMPORT "+name+"Cpp,"+name+"HC,");
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"GuestCpp,");
      check(destination(name),name+"GuestCpp(");
    }
    for (const std::string name:{"DocSprite","Sprite"}) {
      check(destination(name),"CDocEntry *"+name+"(");
      check(destination(name+"GuestCpp"),name+"GuestCpp(");
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"GuestCpp,");
      check(destination(name+"Cpp"),"SPRITE_DRAW_IMPORT "+name+"Cpp,"+name+"HC,");
      check(destination("__unholyos_sysv."+name+"Cpp"),"SPRITE_DRAW_IMPORT "+name+"Cpp,"+name+"HC,");
    }
    check(destination("SpritePopUpTransform"),"SPRITE_DRAW_IMPORT SpritePopUpTransform,PopUpTransformHC,1");
    check(destination("DocGetKeyCpp"),"DocGetKeyCpp(");
    check(destination("GetStrHC"),"GetStrHC:");
    for (const std::string name:{"ScanKey","GetKey","GetChar","GetS","DocGetKey",
                                 "DocScanLine","DocGetStr2","CmdLinePmt","GetI64","GetF64","GetDate"})
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,");
    for (const std::string name:{"RedSeaFileFind","FAT32FileFind","RedSeaFileRead","FAT32FileRead",
                                 "RedSeaFilesFind","FAT32FilesFind","FilesFind2",
                                 "RedSeaMkDir","FAT32MkDir"}) {
      check(destination(name+"Cpp"),name+"Cpp(");
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"Cpp,");
    }
    check(destination("FilesFindSubCpp"),"FilesFindSubCpp(");
    for (const std::string name:{"RedSeaFilesFind","FAT32FilesFind"})
      check(destination(name+"SubHC"),"HOLYC_COMMAND "+name+"SubHC,FilesFindSubCpp,5,0,0,"+name+"HC");
    for (const std::string name:{"DrvNextFreeLet","DrvMakeFreeSlot","BlkDevNextFreeSlot",
                                 "Drv2Let","Let2Let","RedSeaValidate","BlkWriteZero",
                                 "BlkDevDel","ATAMount","RedSeaISO"}) {
      check(destination(name+"Cpp"),name+"Cpp(");
      if (name=="RedSeaISO" || name=="RedSeaValidate" || name=="BlkWriteZero" ||
          name=="BlkDevDel" || name=="ATAMount")
        check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,");
      else
        check(destination(name+"HC"),name+"HC:");
    }
    for (const std::string name:{"DrvMap","DrvTextAttrGet","Let2BlkDevType"})
      check(destination(name+"HC"),"HOLYC_CPP "+name+"HC,"+name+"Cpp,");
    for (const std::string name:{"Mat4x4IdentNew","Mat4x4New","Mat4x4MulMat4x4New"})
      check(destination(name+"HC"),"MATRIX_NEW "+name+"HC,");
    for (const std::string name:{"DCAlias","DCNew","DCDel","DCDepthBufAlloc","DCCopy"}) {
      const auto source=destination(name);
      RedSeaMedia::Require(source.starts_with("Adam/Gr/GrDC.HC,"),"Wrong drawing source for "+name);
      check(source,name+"(");
      check(destination(name+"GuestCpp"),name+"GuestCpp(");
      check(destination(name+"Cpp"),name+"Cpp(");
      check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+name+"GuestCpp,");
    }
    for (const std::string name:{"BlkDevInit","BlkRead","BlkWrite","Cd","Del","Dir","DirContextNew",
                                 "DirContextDel","Name2DirClus","Name2ParentDirClus",
                                 "Drv","DrvSerialNum","DrvModelNum","DrvRep","DskCacheInvalidate","DskChg",
                                 "PutFileLink","PutDirLink","HomeSet",
                                 "MStrUtil","ExtChg","ExtDft",
                                 "DirCur","DirFile","DirMk","DirNameAbs","DskCacheInit","FBlkRead",
                                 "FBlkWrite","FClose","FOpen","FileNameAbs","FileRead",
                                 "FileWrite","FileFind","FilesFind","IsDir","BlkDevAdd"}) {
      const auto callee=name+(name=="FilesFind"?"AdapterCpp":"GuestCpp");
      const auto guest=destination(callee),native=destination(name+"Cpp");
      RedSeaMedia::Require(destination(name)==guest && native!=guest,"Wrong guest entry for "+name);
      check(guest,callee+"(");
      check(native,name+"Cpp(");
      if (name=="BlkRead" || name=="BlkWrite")
        check(destination(name+"HC"),"BLK_TRANSFER "+name+"HC,"+name+"GuestCpp");
      else
        check(destination(name+"HC"),"HOLYC_COMMAND "+name+"HC,"+callee+",");
      if (name=="FilesFind")
        check(destination("FilesFindGuestCpp"),"FilesFindGuestCpp(");
    }
  }
};
