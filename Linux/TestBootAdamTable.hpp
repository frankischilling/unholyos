#pragma once

inline void CAdamSourceAllocations::VerifyTable(uint64_t table,uint64_t dictionary)
{
  std::map<std::pair<uint32_t,std::string>,unsigned> seen;
  auto definition=[&](uint32_t type,const std::string &name) {
    auto n=++seen[{type,name}];
    Check(n==1 || (n==2 && ((type==HTT_FUN && (name=="DrawIt" || name=="MakeAll")) ||
                              (type==HTT_GLBL_VAR && name=="winmgr"))),
          ("Repeated Adam definition "+name).c_str());
  };
  const auto header = Read<4>(table);
  Check(header[0]==dictionary && header[1] == 1023 && !header[2],
        "Adam startup namespace inherited the wrong table");
  for (size_t i = 0; i < 1024; i += 64) {
    const auto buckets = Read<64>(header[3] + i * 8);
    for (auto address : buckets)
      while (address) {
        const auto entry = Read<3>(address);
        const auto type = uint32_t(entry[2]) & 0x1FFFF;
        if (BootRecord(vm,*boot_symbols,type,entry[1])) {
          address=entry[0];
          continue;
        }
        if (type == 0x10 || type == 0x20) {
          Allocation(address, 0, 5 * 128);
          const auto cls = Read<16>(address);
          String(cls[1]);
          String(cls[3]);
          String(cls[4]);
          String(cls[6]);
          Check(!cls[5] && !cls[7], "Unexpected Adam class relocation metadata");
          const auto name=ReadGuestName(vm,cls[1]);
          definition(type,name);
          const bool classes=!cls[3] || ReadGuestName(vm,cls[3]).starts_with("FL:::/");
          if (classes && cls[3]) {
            InputHeaders::Record(vm,name,cls,input_symbols);
            SoundHeaders::Record(vm,name,cls,split_sound);
            kernel_header.Record(vm,name,cls);
          }
          if (name=="CPlannedDrv") {
            Check(classes && uint32_t(cls[2])==HTT_CLASS && cls[8]==25 &&
                      ReadGuestName(vm,cls[3])=="FL:::/Adam/ABlkDev/DskPrt.HC,6" &&
                      ReadGuestName(vm,cls[4])==DiskHeaders::partition_index &&
                      disk_symbols.insert(name).second,"Invalid partition plan declaration");
          } else if (name=="CFMUncollapsedLst") {
            FileManagerHeaders::List(vm,classes,cls,fm_symbols);
          } else if (name=="CWho" || name=="CCPURep") {
            Check(classes,"Report class in the wrong Adam table");
            ReportHeaders::Declaration(vm,report_symbols,name,ReadGuestName(vm,cls[3]),cls[4],cls[2],0);
          } else if (name=="CEdLineGoTo" || name=="CEdFindText") {
            const auto link=ReadGuestName(vm,cls[3]);
            const bool line=name=="CEdLineGoTo";
            Check(classes && uint32_t(cls[2])==HTT_CLASS && cls[8]==(line ? 8 : 304) &&
                      (line ? NativeDeclaration(name,link,cls[4])=="class CEdLineGoTo"
                            : link=="FL:::/Kernel/KernelA.HH,1234" &&
                              ReadGuestName(vm,cls[4])=="DolDoc") &&
                      doc_symbols.insert(name).second,
                  "Invalid editor form definition");
          } else if (name=="CMusicGlbls" || name=="CSoundEffectFrame") {
            const bool music=name=="CMusicGlbls";
            const auto line=NativeDeclaration(name,ReadGuestName(vm,cls[3]),cls[4]);
            Check(classes && (music ? !music_class : !sound_class) &&
                      cls[8]==(music ? sizeof(CMusicGlbls) : sizeof(CSoundEffectFrame)) &&
                      line.starts_with(music ? "public class " : "class ") &&
                      uint32_t(cls[2])==(HTT_CLASS | (music ? HTF_PUBLIC : 0)),
                  "Invalid native sound class");
            if (music)
              music_class=address;
            else
              sound_class=true;
          } else if (!classes) {
            const auto link = ReadGuestName(vm, cls[3]);
            if (name=="CTransformForm") {
              Check(uint32_t(cls[2])==HTT_CLASS && cls[8]==72 &&
                        link.ends_with(":/Adam/DolDoc/DocGr.HC,54") &&
                        cls[4] && ReadGuestName(vm,cls[4])=="Graphics/Input",
                    "Invalid original CTransformForm declaration");
            } else if (name == "CGrGlbls") {
              Check(!gr_class && cls[8] == sizeof(CGrGlbls) &&
                        uint32_t(cls[2]) == (HTT_CLASS | HTF_PUBLIC) &&
                        link.find("/Adam/Gr/GrGlbls.HC,") != std::string::npos,
                    "Invalid original CGrGlbls declaration");
              gr_class = address;
            } else if (name == "CHeapLog" || name == "CHeapLogHash") {
              Check(HeapLogSource(link) && uint32_t(cls[2]) == HTT_CLASS &&
                        cls[8] == (name == "CHeapLog" ? 72 : 16) &&
                        heap_log_classes.insert(name).second,
                    "Invalid original heap logger class");
            } else if (name == "CFFRay")
              FloodRayClass(cls, link);
            else if (name == "CEdSprite") {
              Check(!edit_class && cls[8] == 88 && uint32_t(cls[2]) == HTT_CLASS &&
                        link.starts_with("FL:") &&
                        link.find("/Adam/Gr/SpriteEd.HC,") != std::string::npos &&
                        cls[4] && ReadGuestName(vm, cls[4]) == "Graphics/Sprite;Sprites",
                    "Invalid original sprite control point class");
              edit_class=true;
            }
            else if (link.find("/Adam/Gr/SpriteMesh.HC,") != std::string::npos) {
              static const std::map<std::string, uint64_t> sizes{
                  {"CMeshEdVertex", sizeof(CMeshEdVertex)},
                  {"CMeshEdTri", sizeof(CMeshEdTri)}, {"CMeshFrame", sizeof(CMeshFrame)}};
              const auto mesh = sizes.find(name);
              Check(mesh != sizes.end() && cls[8] == mesh->second &&
                        uint32_t(cls[2]) == HTT_CLASS && link.starts_with("FL:") &&
                        cls[4] && ReadGuestName(vm, cls[4]) == "Graphics/Mesh" &&
                        mesh_classes.insert(name).second,
                    ("Invalid mesh editor class " + name).c_str());
            } else
              Check(sprite_classes.insert(name).second && link.starts_with("FL:") &&
                      link.find("/Adam/Gr/Gr.HH,") != std::string::npos &&
                      bool(cls[2] & HTF_PUBLIC) == name.starts_with("CSprite"),
                  ("Invalid original sprite class " + name).c_str());
          }
          if (address==gr_class)
            Members(cls[11],0,graphics_callbacks,cls[3]);
          else
            Members(cls[11],0);
        } else if (type == 0x40) {
          FunctionRecord(address);
          auto fun=Read<21>(address);
          String(fun[1]);
          String(fun[3]);
          String(fun[4]);
          String(fun[6]);
          Check(!fun[7] && !fun[20],
                "Unexpected Adam function relocation metadata");
          const auto name = ReadGuestName(vm, fun[1]);
          definition(type,name);
          // A native map now belongs to the typed record. Check its
          // allocation and rows before checking the original header.
          if (fun[5]) {
            auto pc=ReadPhysical<1>(vm,fun[5]+8,'w')[0];
            if (Contains(kernel_payload,pc,1) || Contains(compiler_payload,pc,1)) {
              const auto bounds=Contains(kernel_payload,pc,1) ? kernel_payload : compiler_payload;
              Check(boot_symbols->exports.at(name)==pc,
                    ("Unexpected native line table for "+name).c_str());
              NativeMap({fun[3],fun[5],pc,bounds.first,bounds.second},true);
              fun[5]=0;
              auto link=ReadGuestName(vm,fun[3]);
              if (uint16_t(fun[10]>>48)&FF__EXTERN) {
                Check(link.starts_with("FL:") && link.size()>5 && link[3]!=':' && link[4]==':',
                      ("Invalid source on mapped declaration "+name).c_str());
                fun[3]=0;
              }
            }
          }
          std::span<const CAdamCallback> handlers;
          if (fun[5]) {
            if (name=="KeyMapKeyMStrPrint" || name=="KeyMapKeyPrint")
              handlers={&key_handler,1};
            else
              for (const auto &[parent,plot] : plot_handlers)
                if (name==parent) {
                  handlers={&plot,1};
                  break;
                }
          }
          Members(fun[11],0,handlers,fun[3]);
          if (TaskHeaders::Match(vm,*boot_symbols,task_symbols,name,type,fun[3],fun[19],fun[10]>>48,fun[6]) ||
              FunctionBinding(name,fun,KernelBindings::functions,"FL:::/",kernel_symbols) ||
              CompilerHeaders::Match(vm,*boot_symbols,name,fun,compiler_symbols) ||
              FunctionBinding(name,fun,BootHeaders::bindings,BootHeaders::root,installers.functions) ||
              FunctionBinding(name,fun,GodHeaders::functions,GodHeaders::root,god_symbols) ||
              FunctionBinding(name,fun,JobHeaders::bindings,"FL:::/Kernel/",job_symbols) ||
              FunctionBinding(name,fun,SoundHeaders::functions,SoundHeaders::root,split_sound) ||
              FunctionBinding(name,fun,DiskHeaders::bindings,"FL:::/Kernel/BlkDev/",disk_symbols) ||
              FunctionBinding(name,fun,DiskHeaders::checks,"FL:::/Adam/ABlkDev/",disk_symbols) ||
              FunctionBinding(name,fun,DiskHeaders::paths,"FL:::/Kernel/",disk_symbols) ||
              FunctionBinding(name,fun,DiskHeaders::commands,"FL:::/Adam/ABlkDev/",disk_symbols) ||
              FunctionBinding(name,fun,ControlHeaders::adam,"FL:::/Adam/",control_symbols) ||
              FunctionBinding(name,fun,ControlHeaders::functions,
                              "FL:::/Adam/Ctrls/",control_symbols) ||
              FunctionBinding(name,fun,MacroHeaders::functions,
                              "FL:::/Adam/DolDoc/",macro_symbols) ||
              FunctionBinding(name,fun,WidgetHeaders::functions,
                              "FL:::/Adam/DolDoc/",widget_symbols) ||
              FunctionBinding(name,fun,FileManagerHeaders::functions,
                              "FL:::/Adam/ABlkDev/",fm_symbols) ||
              FunctionBinding(name,fun,DiskHeaders::images,"FL:::/Adam/Opt/Boot/",disk_symbols) ||
              FunctionBinding(name,fun,DiskHeaders::iso_paths,"FL:::/Adam/Opt/Boot/",disk_symbols) ||
              FunctionBinding(name,fun,DiskHeaders::reports,"FL:::/Adam/Opt/Utils/",disk_symbols) ||
              FunctionBinding(name,fun,InputHeaders::desktop,InputHeaders::adam_root,input_symbols) ||
              FunctionBinding(name,fun,InputHeaders::functions,"FL:::/Kernel/",input_symbols) ||
              FunctionBinding(name,fun,PopUpHeaders::editing,PopUpHeaders::root,popup_symbols) ||
              FunctionBinding(name,fun,PopUpHeaders::bindings,PopUpHeaders::root,popup_symbols) ||
              MathHeaders::Match(vm,*boot_symbols,name,fun,math_symbols) ||
              MemoryHeaders::Match(vm,*boot_symbols,name,fun,memory_symbols) ||
              ProcessorHeaders::Match(vm,*boot_symbols,name,fun,processor_symbols))
            adam_runtime.insert(name);
          else if (name=="ProgressBarsRegTf") {
            Check(uint32_t(fun[2])==HTT_FUN && fun[3] && fun[4] && !fun[5] && !fun[6] &&
                      ReadGuestName(vm,fun[3])=="FL:::/Adam/Win.HC.Z,13" &&
                      ReadGuestName(vm,fun[4])=="Windows" && (fun[10]>>48)==FF_RET1 &&
                      uint32_t(fun[17])==1 && Contains(compiler_payload,fun[19],1) &&
                      control_symbols.insert(name).second,"Invalid progress registry callback");
          } else if (name=="MakeAll") {
            installers.MakeAll(vm,fun);
            Check(Contains(compiler_payload,fun[19],1),"Invalid MakeAll address");
          } else if (name=="CInit") {
            Check(fun[3] && ReadGuestName(vm,fun[3])=="FL:::/Compiler/CMain.HC.Z,691" &&
                      fun[4] && ReadGuestName(vm,fun[4])=="Compiler" && !fun[5] && !fun[6] &&
                      !(fun[2]&(HTF_PUBLIC|HTF_UNRESOLVED)) && (fun[10]>>48)==FF_RET1 &&
                      uint32_t(fun[17])==1 && fun[19]==boot_symbols->exports.at(name) &&
                      adam_runtime.insert(name).second,
                  "Invalid CInit binding");
          } else if (const auto *home=HomeSignature(name)) {
            Check(home->Matches(vm,fun) &&
                      Read<1>(fun[16] + offsetof(CHashClass, size))[0]==home->return_size &&
                      home_functions.emplace(home->Label(),fun[19]).second,
                  ("Invalid Home function " + name).c_str());
          } else if (fun[3]) {
            const auto link = ReadGuestName(vm, fun[3]);
            const bool shortcut=link.starts_with(shortcut_link);
            const bool screen=link.starts_with(screen_link);
            const bool recording=link.starts_with(recording_link);
            if (link.starts_with(term_link) || link.starts_with(doc_link) ||
                link.starts_with(find_link) || link.starts_with(debug_link)) {
              auto &symbols=link.starts_with(debug_link) ? debug_symbols : doc_symbols;
              const auto line=NativeDeclaration(name,link,fun[4]);
              Check(uint16_t(fun[10]>>48)==(name=="DocTermNew" ? 0 : FF_RET1) &&
                        !fun[5] && !fun[6] && !(fun[2]&HTF_UNRESOLVED) &&
                        fun[19]==boot_symbols->exports.at(name) &&
                        bool(fun[2]&HTF_PUBLIC)==line.starts_with("public ") &&
                        line.find(name+"(")!=std::string_view::npos &&
                        symbols.insert(name).second,
                    ("Invalid Adam binding "+name).c_str());
              adam_runtime.insert(name);
            } else if (link.starts_with(registry_link) || link.starts_with(install_link)) {
              const auto line=NativeDeclaration(name,link,fun[4]);
              const bool variadic=name=="RegWrite" || name=="RegAppend" || name=="AOnce" ||
                  name=="Once" || name=="AOnceDrv" || name=="OnceDrv";
              const auto flags=variadic ? FF_DOT_DOT_DOT : uint32_t(fun[17]) ? FF_RET1 : 0;
              Check(uint16_t(fun[10]>>48)==flags && !fun[5] && !fun[6] && !(fun[2]&HTF_UNRESOLVED) &&
                        fun[19]==boot_symbols->exports.at(name) &&
                        bool(fun[2]&HTF_PUBLIC)==line.starts_with("public ") &&
                        line.find(name+"(")!=std::string_view::npos,
                    ("Invalid registry binding "+name).c_str());
              adam_runtime.insert(name);
            } else if (name=="LoadDocDefines") {
              Check(link=="FL:::/Adam/ADefine.HC.Z,3" && fun[4] &&
                        ReadGuestName(vm,fun[4])=="Define;Char/Define" && !fun[5] &&
                        uint32_t(fun[2])==HTT_FUN && !(fun[10]>>48) && !fun[17] &&
                        fun[19]==boot_symbols->exports.at(name) && report_symbols.insert(name).second,
                    "Invalid LoadDocDefines binding");
              adam_runtime.insert(name);
            } else if (link.starts_with("FL:::/Adam/AHash.HC.Z,") ||
                link.starts_with("FL:::/Adam/CPURep.HC.Z,")) {
              ReportHeaders::Declaration(vm,report_symbols,name,link,fun[4],fun[2],fun[17]);
              Check((fun[10]>>48)==FF_RET1 &&
                        !fun[5] && fun[19]==boot_symbols->exports.at(name),
                    ("Invalid report binding "+name).c_str());
              adam_runtime.insert(name);
            } else if (auto it=kernel_debug.find(name);it!=kernel_debug.end()) {
              const auto &entry=it->second;
              Check(link==entry.link && fun[4] && ReadGuestName(vm,fun[4])==entry.help &&
                        bool(fun[2]&HTF_PUBLIC)==entry.published && !(fun[2]&HTF_UNRESOLVED) &&
                        !fun[5] && !fun[6] && uint32_t(fun[17])==entry.argc &&
                        uint16_t(fun[10]>>48)==entry.flags &&
                        fun[19]==boot_symbols->exports.at(name) &&
                        kernel_debug_symbols.insert(name).second,
                    ("Invalid kernel debugger binding "+name).c_str());
              adam_runtime.insert(name);
            } else if (link.starts_with("FL:::/Kernel/KMisc.HC.Z,")) {
              Check(uint16_t(fun[10]>>48)==(uint32_t(fun[17]) ? FF_RET1 : 0) && !fun[6] &&
                        (fun[2]&(HTF_PUBLIC|HTF_UNRESOLVED))==HTF_PUBLIC && !fun[5] &&
                        fun[19]==boot_symbols->exports.at(name) &&
                        ReadGuestName(vm,fun[4])==(name=="ScrnCast" ?
                            "ScrnCast;Cmd Line (Typically)" : "Snd") &&
                        speaker_functions.insert(name).second,
                    ("Invalid kernel sound function "+name).c_str());
              adam_runtime.insert(name);
            } else if (recording || screen || shortcut || link.starts_with(sound_link)) {
              const auto line=NativeDeclaration(name,link,fun[4]);
              auto &functions=recording ? recording_functions : screen ? screen_functions :
                  shortcut ? shortcut_functions : sound_functions;
              const auto argc=recording ? (name=="GR2MV" ? 3U : name=="SndShift" ? 2U : 4U) :
                  screen && name=="DCBlotColor8" ? 2U :
                  unsigned(shortcut || name=="GrScaleZoom" ||
                           name=="GrUpdateTaskODEs" || name=="GrUpdateTaskWin");
              Check(uint16_t(fun[10]>>48)==(uint32_t(fun[17]) ? FF_RET1 : 0) &&
                        !(fun[2]&HTF_UNRESOLVED) && !fun[5] && !fun[6] &&
                        fun[19]==boot_symbols->exports.at(name) &&
                        bool(fun[2]&HTF_PUBLIC)==line.starts_with("public ") &&
                        line.find(name+"(")!=std::string_view::npos &&
                        (!(shortcut || screen || recording) || uint32_t(fun[17])==argc) &&
                        functions.insert(name).second,
                    ("Invalid native Adam function " + name).c_str());
            } else if (link.find("/Adam/Gr/GrExt.HC,") != std::string::npos) {
              Check(link.starts_with("FL:") && !fun[5] && fun[19] &&
                        !(fun[2] & HTF_UNRESOLVED) &&
                        !(uint16_t(fun[10]>>48)&(CF_EXTERN|FF__EXTERN)) &&
                        fun[19]==boot_symbols->exports.at(name) &&
                        graphics_declarations.contains(name) && graphics_bound.insert(name).second,
                    ("Invalid graphics binding " + name).c_str());
            } else if (auto *image = AsmSource(link);
                       image && (uint16_t(fun[10] >> 48) & FF__EXTERN)) {
              const bool exported = image->aliases.data() == text_aliases ||
                                    name == "IsPixCovered0";
              Check(link.starts_with("FL:") && bool(fun[2] & HTF_PUBLIC) == exported &&
                        fun[4] && ReadGuestName(vm,fun[4])==image->help &&
                        !(fun[2] & HTF_UNRESOLVED) && !fun[5] && fun[19] &&
                        image->functions.emplace(name, fun[19]).second,
                    ("Invalid Adam assembler function " + name).c_str());
            } else if (link.find("/Adam/DolDoc/DocGr.HC,")!=std::string::npos)
              DocGrFunction(name,link,fun);
            else if (link.find("/Adam/AExts.HC,") == std::string::npos)
              SourceFunction(name, fun);
            else {
              const auto flags = uint16_t(fun[10] >> 48);
              const bool unresolved=flags&CF_EXTERN;
              Check(link.starts_with("FL:") && !fun[5] && fun[19] &&
                        !(flags&FF__EXTERN) && !(fun[2]&HTF_UNRESOLVED) &&
                        fun[19]==boot_symbols->exports.at(unresolved ? "UndefinedExtern" : name) &&
                        adam_declarations.insert(name).second,
                    ("Invalid declaration from Adam/AExts.HC "+name).c_str());
              if (!unresolved)
                adam_bound.insert(name);
            }
          } else {
            Check((uint16_t(fun[10] >> 48) & 0x2000) && fun[19] && !fun[5],
                  ("Adam runtime header is unbound or has a source map "+name).c_str());
            adam_runtime.insert(name);
          }
        } else if (type == 8) {
          const auto var = Read<17>(address);
          const auto name = ReadGuestName(vm, var[1]);
          definition(type,name);
          const bool registry=name=="sys_registry_doc" || name=="sys_msg_flags" ||
                              name=="registry_version" || name=="ins_reg";
          const bool colors=name=="highlight_hash_type_colors";
          const bool bound=colors || TaskHeaders::Match(vm,*boot_symbols,task_symbols,name,type,var[3],var[15],var[9],var[6]) ||
                           MemoryHeaders::Alias(vm,*boot_symbols,name,var,memory_symbols) ||
                           InputHeaders::Alias(vm,*boot_symbols,name,var,input_symbols) ||
                           ControlHeaders::MenuAlias(vm,*boot_symbols,name,var,control_symbols) ||
                           MacroHeaders::Alias(vm,*boot_symbols,name,var,macro_symbols) ||
                           WidgetHeaders::Footer(vm,*boot_symbols,name,var,widget_symbols) ||
                           FileManagerHeaders::Alias(vm,*boot_symbols,name,var,fm_symbols) ||
                           ReportHeaders::ProfileAlias(vm,*boot_symbols,name,var,report_symbols) ||
                           GlobalHeaders::Alias(vm,*boot_symbols,name,var,global_symbols) ||
                           GodHeaders::SongTable(vm,*boot_symbols,name,var,god_symbols) ||
                           ProcessorHeaders::Alias(vm,*boot_symbols,name,var,processor_symbols);
          // A native map supplies source links for storage aliases too.
          // AExts.HC's winmgr extern still belongs to the HolyC compiler.
          const bool alias=(var[9]&(GVF_ALIAS|GVF_EXTERN))==GVF_ALIAS;
          const bool from_source = var[3] && !registry && !bound && !alias &&
                                   (name!="winmgr" || !(var[2]&HTF_PUBLIC)) &&
                                   name!="music";
          Allocation(address, from_source ? 0 : 1, sizeof(CHashGlblVar), name);
          String(var[1]);
          String(var[3]);
          String(var[4]);
          String(var[6]);
          Check(!var[5] && !var[7], "Unexpected Adam global relocation metadata");
          if (!from_source)
            Check(bool(var[9]&GVF_ARRAY)==bool(var[12]),
                  ("Array flag and dimensions disagree for "+name).c_str());
          const auto data = var[offsetof(CHashGlblVar, data_addr) / 8];
          if (registry) {
            const auto line=NativeDeclaration(name,ReadGuestName(vm,var[3]),var[4]);
            Check(data==boot_symbols->exports.at(name) && !var[6] &&
                      var[9]==(name=="sys_msg_flags" ? GVF_ARRAY : 0) &&
                      bool(var[2]&HTF_PUBLIC)==line.starts_with("public "),
                  ("Invalid registry global "+name).c_str());
          } else if (colors) {
            Check(uint32_t(var[2])==HTT_GLBL_VAR && var[3] && ReadGuestName(vm,var[3])==
                      "FL:::/Adam/DolDoc/DocHighlight.HC.Z,3" &&
                      var[4] && ReadGuestName(vm,var[4])=="DolDoc/Misc" &&
                      !var[6] &&
                      var[8]==68 && var[9]==GVF_ARRAY &&
                      var[12] && Read<3>(var[12])[1]==17 &&
                      Contains(compiler_payload,data,68) && data==boot_symbols->exports.at(name) &&
                      popup_symbols.insert(name).second,"Invalid DocHighlight color table");
          } else if (name == "gr") {
            Check(!gr_data && var[8] == sizeof(CGrGlbls) &&
                      !var[6] && !var[9] && data==boot_symbols->exports.at(name) &&
                      ReadGuestName(vm, var[3]).find("/Adam/Gr/GrGlbls.HC,") !=
                          std::string::npos,
                  "Invalid graphics storage alias");
            gr_data = data;
            gr_type = var[offsetof(CHashGlblVar, var_class) / 8];
          } else if (name=="ms_paint_palette") {
            Check(data==boot_symbols->exports.at(name) && var[8]==16 &&
                      var[9]==(GVF_ARRAY|GVF_ALIAS) && var[12] && Read<3>(var[12])[1]==16 &&
                      ReadPhysical<2>(vm,data)==std::array<uint64_t,2>{
                        0x0803050106020400,0x0F0B0D090E0A0C07},
                  "Invalid BMP palette alias or color order");
          } else if (name=="scrncast") {
            Check(!capture_data && data==boot_symbols->exports.at(name) &&
                      var[8]==sizeof(CScrnCastGlbls) && !var[6] && var[9]==GVF_ALIAS &&
                      ReadGuestName(vm,var[3])=="FL:::/Kernel/KGlbls.HC.Z,29" &&
                      ReadGuestName(vm,var[4])=="ScrnCast;Cmd Line (Typically)",
                  "Invalid screen recording storage alias");
            capture_data=true;
          } else if (name=="music") {
            const auto link=ReadGuestName(vm,var[3]);
            const auto line=NativeDeclaration(name,link,var[4]);
            Check(!music_data && data && var[8]==sizeof(CMusicGlbls) &&
                      !var[6] && !var[9] && data==boot_symbols->exports.at(name) &&
                      line.starts_with("} music="),
                  "Invalid music storage alias");
            music_data=data;
            music_type=var[offsetof(CHashGlblVar,var_class)/8];
          } else if (name == "gr_palette_std" || name == "gr_palette_gray" ||
                     name == "gr_rainbow_10") {
            const auto link = ReadGuestName(vm, var[3]);
            const auto count = name == "gr_rainbow_10" ? 10 : COLORS_NUM;
            const auto size = name == "gr_rainbow_10" ? 10 : COLORS_NUM * sizeof(CBGR48);
            Check(link.starts_with("FL:") && link.find("/Adam/Gr/GrPalette.HC,") !=
                        std::string::npos && uint32_t(var[2]) == (HTT_GLBL_VAR | HTF_PUBLIC) &&
                      var[8] == size && var[9] == GVF_ARRAY && !var[6] && var[12] &&
                      Read<3>(var[12])[1] == uint64_t(count) && palette_arrays.insert(name).second,
                  "Invalid original palette global");
            Allocation(data, 0, size);
          } else if (name == "gr_x_offsets" || name == "gr_y_offsets" ||
                     name == "gr_x_offsets2" || name == "gr_y_offsets2") {
            const auto link=ReadGuestName(vm,var[3]);
            const uint64_t count=name.ends_with('2')?4:8;
            Check(link.starts_with("FL:") &&
                      link.find("/Adam/Gr/GrMath.HC,")!=std::string::npos &&
                      uint32_t(var[2])==(HTT_GLBL_VAR|HTF_PUBLIC) &&
                      var[8]==count*sizeof(uint64_t) && var[9]==GVF_ARRAY && !var[6] &&
                      var[12] && Read<3>(var[12])[1]==count && math_arrays.insert(name).second,
                  "Invalid original graphics offsets");
            Allocation(data,0,var[8]);
          } else if (var[3] && (name == "polypt_map" || name == "sprite_elem_base_sizes")) {
            SpriteArray(name, var, data);
          } else if (name == "sys_clip_vertex_head" || name == "sys_clip_tri_head") {
            const auto size = name == "sys_clip_vertex_head" ?
                              sizeof(CMeshEdVertex) : sizeof(CMeshEdTri);
            const auto link = ReadGuestName(vm, var[3]);
            Check(uint32_t(var[2]) == HTT_GLBL_VAR && var[8] == size && !var[9] &&
                      link.starts_with("FL:") &&
                      link.find("/Adam/Gr/SpriteMesh.HC,") != std::string::npos &&
                      mesh_clipboards.insert(name).second,
                  "Invalid original mesh clipboard declaration");
            Allocation(data, 0, size);
            Check(Read<2>(data) == std::array<uint64_t, 2>{data,data},
                  "Original mesh clipboard was not initialized");
          } else if (name == "heaplog_head" || name == "heaplog_hc" ||
                     name == "heaplog_hc_watched") {
            Check(uint32_t(var[2]) == HTT_GLBL_VAR && var[8] == sizeof(uint64_t) &&
                      !var[9] && HeapLogSource(ReadGuestName(vm, var[3])) &&
                      heap_log_globals.insert(name).second,
                  "Invalid original heap logger global");
            Allocation(data, 0, sizeof(uint64_t));
            if (name != "heaplog_hc_watched")
              Check(!Read<1>(data)[0], "Heap logger initialized global starts nonzero");
          } else if (name == "ode_alloced_factor") {
            const auto link = ReadGuestName(vm, var[3]);
            Check(!ode_factor && var[8] == sizeof(double) && !var[9] &&
                      link.starts_with("FL:") &&
                      link.find("/Adam/AMathODE.HC,") != std::string::npos,
                  "ODE time budget is not owned by the original source");
            Allocation(data, 0, sizeof(double));
            ode_factor = true;
          } else if (!bound && name!="winmgr")
            Check(!var[6] && (var[9]&GVF_ALIAS), ("Invalid kernel alias "+name).c_str());
          if (name=="winmgr")
            ControlHeaders::WinManager(vm,*boot_symbols,var,adam_winmgr,native_winmgr);
          Dimensions(var[12]);
          if (var[11])
            Callback(var[11], 0);
        } else if (type == 4) {
          const auto before=used[1];
          Allocation(address, 1, 88);
          const auto def = Read<11>(address);
          std::string name;
          String(def[1],&name);
          Check(!def[5] && !def[6] && !def[7],
                "Unexpected Adam define relocation metadata");
          const auto src=def[3]?ReadGuestName(vm,def[3]):std::string{};
          if ((!def[3] || src.starts_with("FL:::/")) && !src.starts_with(BootHeaders::root) &&
              !name.starts_with("SPE_") && name!="ST_BIBLE_LINES") {
            std::string link,help,value;
            String(def[3],&link);
            String(def[4],&help);
            String(def[8],def[3] ? &value : nullptr);
            if (link.starts_with("FL:::/Kernel/KernelA.HH,")) {
              kernel_header.CheckSource(kernel_lines,name,link,help,value,def);
            } else if (link.starts_with("FL:::/Compiler/CompilerA.HH,")) {
              kernel_header.CheckSource(compiler_lines,name,link,help,value,def);
            } else if (link.starts_with("FL:::/Adam/ABlkDev/DskPrt.HC,") ||
                       link.starts_with("FL:::/Adam/Opt/Utils/Diff.HC,") || link.starts_with("FL:::/Adam/Opt/Utils/Find.HC,")) {
              DiskHeaders::DiskDefine(vm,def,disk_symbols);
            } else if (ControlHeaders::IsControlDefine(link)) {
              Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX,
                    "Invalid control define");
              ControlHeaders::Define(name,link,help,value,control_symbols);
            } else if (link.starts_with(MacroHeaders::source)) {
              MacroHeaders::Define(def,name,link,help,value,macro_symbols);
            } else if (link.starts_with(WidgetHeaders::source)) {
              Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX,
                    "Invalid widget define");
              WidgetHeaders::Define(name,link,help,value,widget_symbols);
            } else if (link.starts_with(FileManagerHeaders::source)) {
              Check(uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX,"Invalid file manager define");
              FileManagerHeaders::Define(name,link,help,value,fm_symbols);
            } else if (link.starts_with(GodHeaders::song)) {
              GodHeaders::Duration(def,name,link,help,value,god_symbols);
            } else if (link.starts_with(SoundHeaders::root)) {
              SoundHeaders::Define(def,name,link,help,value,split_sound);
            } else if (name=="GOD_BAD_BITS" || name=="GOD_GOOD_BITS") {
              GodHeaders::Bits(def,name,link,help,value,god_symbols);
            } else if (name=="PCI_DEV_FILE") {
              ProcessorHeaders::DeviceFile(def,link,help,value,processor_symbols);
            } else if (name=="HDR_NUM") {
              Check(link=="FL:::/Adam/AHash.HC.Z,327" && value=="16" &&
                        help=="Info;Hash;Cmd Line (Typically)" && uint32_t(def[2])==HTT_DEFINE_STR &&
                        !def[9] && def[10]==UINT64_MAX && report_symbols.insert(name).second,
                    "Invalid hash depth bound");
            } else if (name=="PF_ARRAY_CNT") {
              Check(link==std::string(ReportHeaders::profile_source)+"4" &&
                        help==ReportHeaders::profiler && value=="0x100000" &&
                        uint32_t(def[2])==HTT_DEFINE_STR && !def[9] && def[10]==UINT64_MAX &&
                        report_symbols.insert(name).second,"Invalid profiler array bound");
            } else if ((def[3] || def[4]) &&
                       !PopUpHeaders::EditorDefine(def,name,link,help,value,popup_symbols)) {
              const auto line=NativeDeclaration(name,link,def[4]);
              Check(line.starts_with("#define ") && uint32_t(def[2])==HTT_DEFINE_STR &&
                        def[10]==UINT64_MAX && !def[9],"Invalid native Adam define");
              if (link.starts_with(registry_link) || link.starts_with(install_link)) {
                Check(line.starts_with("#define "+name+"\t") ||
                          line.starts_with("#define "+name+" "),
                      "Invalid registry definition");
              } else if (link.starts_with(find_link) || link.starts_with(term_link) ||
                         link.starts_with(make_doc_link)) {
                Check(line.starts_with("#define "+name+"\t") && line.ends_with("\t"+value) &&
                          doc_symbols.insert(name).second,
                      ("Invalid editor constant "+name).c_str());
              } else if (name=="MV_FILE_MAX") {
                Check(!movie_limit && link.starts_with(recording_link) &&
                          value=="0x007FF000","Invalid movie file size define");
                movie_limit=true;
              } else {
                Check((name=="SE_NOISE" || name=="SE_SWEEP") &&
                          link.starts_with(sound_link) && value==(name=="SE_NOISE" ? "0" : "1") &&
                          sound_defines.insert(name).second,
                      "Invalid native sound effect define");
              }
            } else
              Check(!def[9] && def[10] == UINT64_MAX,
                    "Unexpected compiler namespace definition");
          } else
            StartupDefine(def,before);
        } else if (type == HTT_HELP_FILE) {
          Allocation(address, 1, sizeof(CHashSrcSym));
          const auto help = Read<8>(address);
          for (auto i:{1,3,4}) String(help[i]);
          const auto name = ReadGuestName(vm, help[1]);
          const auto link=ReadGuestName(vm,help[3]),idx=ReadGuestName(vm,help[4]);
          const struct {
            std::string_view name, source, index;
            bool *registered;
          } docs[]{
              {"/Doc/ODE.DD.Z", "/Adam/AMathODE.HC,", "Math/ODE", &ode_help},
              {"/Doc/TextBase.DD.Z", "/Adam/Gr/GrTextBase.HC,",
               "TextBase Layer;Char/TextBase Layer", &text_help},
              {"/Doc/Transform.DD.Z", "/Adam/Gr/GrDC.HC,",
               "Graphics/Math/3D Transformation", &transform_help},
              {"/Doc/GRFiles.DD.Z", "/Adam/Gr/GrDC.HC,", "Graphics/GR Files", &gr_files_help},
              {"/Doc/Sprite.DD.Z", "/Adam/Gr/SpriteNew.HC,", "Graphics/Sprite;Sprites", &sprite_help},
              {"/Doc/HeapDbg.DD.Z", "/Adam/Opt/Utils/HeapLog.HC,",
               "Debugging/Heap;Memory/Debugging", &heap_log_help},
              {"/Doc/Profiler.DD.Z", "/Adam/Opt/Utils/Profiler.HC,3",
               ReportHeaders::profiler, &profiler_help},
              {"/Doc/DolDoc.DD.Z", "/Adam/DolDoc/MakeDoc.HC.Z,5", "DolDoc", &doldoc_help},
              {"/Doc/Ctrls.DD.Z", "/Adam/Ctrls/MakeCtrls.HC.Z,5", "Ctrls", &ctrls_help},
              {"/Doc/God.DD.Z", "/Adam/God/MakeGod.HC.Z,5", "God", &god_help},
          };
          const auto *doc=std::find_if(std::begin(docs),std::end(docs),[&](const auto &item) {
            return name.ends_with(item.name);
          });
          const bool valid=doc==std::end(docs) ? help_files.erase({name,link,idx})==1 :
              !*doc->registered && link.find(doc->source)!=link.npos && idx==doc->index;
          Check(valid && uint32_t(help[2])==(HTT_HELP_FILE|HTF_PUBLIC) &&
                    !help[5] && !help[6] && !help[7],
                ("Invalid Adam help registration " + name).c_str());
          if (doc!=std::end(docs)) *doc->registered=true;
        } else if (type == HTT_EXPORT_SYS_SYM) {
          Allocation(address, 1, sizeof(CHashExport));
          String(entry[1]);
          const auto name = ReadGuestName(vm, entry[1]);
          const auto symbol = Read<9>(address);
          const auto link = symbol[3] ? ReadGuestName(vm, symbol[3]) : std::string{};
          if (name.starts_with("BHD_") || name.starts_with("BDVD_") ||
              name.starts_with("BMHD_") || name.starts_with("BMHD2_")) {
            String(symbol[3]);
            installers.Label(name,link,symbol);
          } else if (auto *image = AsmSource(link)) {
            String(symbol[3]);
            // CmpFixUpJITAsm copies the source link into a fresh immediate
            // export. The typed _extern keeps the help index.
            Check(uint32_t(symbol[2])==(HTT_EXPORT_SYS_SYM|HTF_IMM) &&
                      link.starts_with("FL:") && !symbol[4] &&
                      !symbol[5] && !symbol[6] && !symbol[7] &&
                      image->exports.emplace(name, symbol[8]).second,
                  ("Invalid Adam assembler label " + name).c_str());
          } else {
            String(symbol[3]);
            Check(std::ranges::any_of(home_signatures,[&](const CHomeSignature &s) {
                      return s.MatchesLabel(name,link);
                    }) && !symbol[4] && !symbol[5] && !symbol[6] && !symbol[7] &&
                    uint32_t(symbol[2]) == (HTT_EXPORT_SYS_SYM | HTF_IMM) &&
                    Contains(compiler_payload,symbol[8],1) &&
                    home_exports.emplace(name, symbol[8]).second,
                "Invalid native Home export");
          }
        } else {
          if (type != 0x200)
            throw std::runtime_error("Unexpected Adam namespace entry " +
                                     ReadGuestName(vm, entry[1]));
          Allocation(address,1,48);
          String(entry[1]);
        }
        address = entry[0];
      }
  }
}
