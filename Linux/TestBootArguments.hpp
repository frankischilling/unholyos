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
}
