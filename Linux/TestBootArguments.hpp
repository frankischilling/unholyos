#pragma once

static void CheckBindingArguments(CMonitor &vm,const std::string &name,uint64_t member)
{
  auto arg=[&](unsigned skip,const char *label,const char *type,unsigned stars=0) {
    for (unsigned i=0;i<skip && member;i++)
      member=ReadPhysical<1>(vm,member)[0];
    Check(member!=0,"Missing function parameter");
    const auto m=ReadPhysical<7>(vm,member);
    Check(m[5] && ReadGuestName(vm,m[5])==label && m[6]>128*stars &&
              uint8_t(ReadPhysical<1>(vm,m[6]+80)[0]>>32)==stars &&
              ReadGuestName(vm,ReadPhysical<1>(vm,m[6]-128*stars+8)[0])==type,
          ("Invalid function parameter "+name+"."+label).c_str());
  };
  if (name=="ExePutS")
    arg(3,"htc","CLexHashTableContext",1);
  else if (name=="MemberMetaData" || name=="MemberMetaFind") {
    arg(0,"st","U8",1);
    arg(1,"ml","CMemberLst",1);
  } else if (name=="Option") {
    arg(0,"num","I64i");
    arg(1,"val","I8i");
  } else if (name=="Cmp")
    arg(3,"mapfile_drv_let","U8");
  else if (name=="LexFirstRem")
    arg(2,"_len","I64");
  else if (name=="SysTry") {
    arg(0,"start_label","U8",1);
    arg(1,"skip_label","U8",1);
  } else if (name=="Busy")
    arg(0,"\xE6S","I64");
  else if (name=="DefineSub")
    arg(1,"dname","U8",1);
  else if (name=="HashAdd")
    arg(0,"tmph","CHash",1);
  else if (name=="StrUtil")
    arg(0,"_src","U8",1);
  else if (name=="PutHex")
    arg(0,"num","I64");
  else if (name=="QSort" || name=="QSortI64")
    arg(name=="QSort" ? 3 : 2,"fp_compare","I64i",1);
  else if (name=="IntEntrySet")
    arg(1,"fp_new_hndlr","I64i",1);
  else if (name=="SinPhaseCont") {
    arg(0,"last_y","F64");
    arg(1,"last_dydt","F64");
    arg(1,"current_amp","F64");
    arg(1,"phase_offset","F64");
  } else if (name=="DVDFileCreate2") {
    arg(0,"out_file","CFile",1);
    arg(1,"tmpde","CDirEntry",1);
    arg(1,"tmpi","CISO1DirEntry",1);
    arg(1,"tmpi2","CISO1DirEntry",1);
    arg(1,"_cur_blk","I64",1);
    arg(1,"parent","CDirEntry",1);
    arg(1,"write","Bool");
    arg(1,"stage2_filename","U8",1);
    arg(1,"_stage2_blk","I64",1);
  } else if (name=="DVDTableLen") {
    arg(0,"tmpde","CDirEntry",1);
    arg(1,"size1","I64",1);
    arg(1,"size2","I64",1);
    arg(1,"cur_depth","I64");
  } else if (name=="DVDFillPathTable") {
    arg(0,"tmpde","CDirEntry",1);
    arg(1,"_itabbuf","CISO1PathEntry",2);
    arg(1,"_itabbuf2","CISO1PathEntry",2);
    arg(1,"parent_entry_num","I64");
    arg(1,"big_endian","Bool");
    arg(1,"first_free","I64",1);
    arg(1,"cur_level","I64");
    arg(1,"output_level","I64");
  } else if (name=="SndWaveCtrlNew") {
    arg(0,"sample_rate","I64");
    arg(1,"sample_bits","I64");
    arg(1,"channels","I64");
    arg(1,"mem_task","CTask",1);
  } else if (name=="SndWaveCtrlDel" || name=="SndWaveAddBuf") {
    arg(0,"swc","CSndWaveCtrl",1);
    if (name=="SndWaveAddBuf") {
      arg(1,"buf","U8",1);
      arg(1,"num_samples","I64");
      arg(1,"_freq","F64");
      arg(1,"_waveform","I64");
      arg(1,"_amp","F64");
      arg(1,"_left","F64");
      arg(1,"_right","F64");
    }
  } else if (name=="SndFileCreate") {
    arg(0,"base_filename","U8",1);
    arg(1,"normalized_vol","F64");
    arg(1,"averaging","F64");
    arg(1,"waveform","I64");
    arg(1,"reverb_delay","F64");
    arg(1,"reverb_intensity","F64");
    arg(1,"time_shift","F64");
  }
}
