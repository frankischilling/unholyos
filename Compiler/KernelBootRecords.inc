static bool CmpKernelBootData(CHashTable *table)
{
  auto *patch=CmpKernelClass(table,"CPatchTableAbsAddr",sizeof(CPatchTableAbsAddr),false);
  auto *gdt_entry=CmpKernelClass(table,"CGDTEntry",sizeof(CGDTEntry));
  auto *gdt=CmpKernelClass(table,"CGDT",sizeof(CGDT));
  auto *limit_base=CmpKernelClass(table,"CSysLimitBase",sizeof(CSysLimitBase));
  auto *ap=CmpKernelClass(table,"CAP16BitInit",sizeof(CAP16BitInit),false);
  auto *kernel=CmpKernelClass(table,"CKernel",sizeof(CKernel));
  auto *red_boot=CmpKernelClass(table,"CRedSeaBoot",sizeof(CRedSeaBoot));
  auto *fat_boot=CmpKernelClass(table,"CFAT32Boot",sizeof(CFAT32Boot));
  auto *dir=CmpKernelClass(table,"CFAT32DirEntry",sizeof(CFAT32DirEntry),false);
  auto *long_dir=CmpKernelClass(table,"CFAT32DirEntryLong",sizeof(CFAT32DirEntryLong),false);
  auto *track=CmpKernelClass(table,"CATAPITrack",sizeof(CATAPITrack),false);
  if (!patch || !gdt_entry || !gdt || !limit_base || !ap || !kernel ||
      !red_boot || !fat_boot || !dir || !long_dir || !track)
    return false;
  auto *u0=FindType("U0",table),*u8=FindType("U8",table);
  auto *u16=FindType("U16",table),*u32=FindType("U32",table);
  auto *u64=FindType("U64",table),*i64=FindType("I64",table);
  const CKernelMember patch_fields[]{
    {"eit_abs_addr",u8,offsetof(CPatchTableAbsAddr,eit_abs_addr)},
    {"abs_addres_cnt",u32,offsetof(CPatchTableAbsAddr,abs_addres_cnt)},
    {"zero",u8,offsetof(CPatchTableAbsAddr,zero)},
    {"abs_addres",u32,offsetof(CPatchTableAbsAddr,abs_addres),1},
  };
  const CKernelMember ap_fields[]{
    {"jmp",u32,offsetof(CAP16BitInit,jmp)},
    {"ap_gdt_ptr",limit_base,offsetof(CAP16BitInit,ap_gdt_ptr)},
  };
  const CKernelMember gdt_entry_fields[]{
    {"lo", u64, offsetof(CGDTEntry, lo)},
    {"hi", u64, offsetof(CGDTEntry, hi)},
  };
  const CKernelMember gdt_fields[]{
    {"null", gdt_entry, offsetof(CGDT, null)},
    {"boot_ds", gdt_entry, offsetof(CGDT, boot_ds)},
    {"boot_cs", gdt_entry, offsetof(CGDT, boot_cs)},
    {"cs32", gdt_entry, offsetof(CGDT, cs32)},
    {"cs64", gdt_entry, offsetof(CGDT, cs64)},
    {"cs64_ring3", gdt_entry, offsetof(CGDT, cs64_ring3)},
    {"ds", gdt_entry, offsetof(CGDT, ds)},
    {"ds_ring3", gdt_entry, offsetof(CGDT, ds_ring3)},
    {"tr", gdt_entry, offsetof(CGDT, tr), MP_PROCESSORS_NUM},
    {"tr_ring3", gdt_entry, offsetof(CGDT, tr_ring3), MP_PROCESSORS_NUM},
  };
  const CKernelMember limit_fields[]{
    {"limit", u16, offsetof(CSysLimitBase, limit)},
    {"base", u8 + 1, offsetof(CSysLimitBase, base)},
  };
  const CKernelMember kernel_fields[]{
    {"h", FindType("CBinFile",table), offsetof(CKernel, h)},
    {"jmp", u32, offsetof(CKernel, jmp)},
    {"boot_src", u32, offsetof(CKernel, boot_src)},
    {"boot_blk", u32, offsetof(CKernel, boot_blk)},
    {"boot_patch_table_base", u32, offsetof(CKernel, boot_patch_table_base)},
    {"sys_run_level", u32, offsetof(CKernel, sys_run_level)},
    {"compile_time", FindType("CDate",table), offsetof(CKernel, compile_time)},
    {"start", u0, offsetof(CKernel, boot_base)},
    {"boot_base", u32, offsetof(CKernel, boot_base)},
    {"mem_E801", u16, offsetof(CKernel, mem_E801), 2},
    {"mem_E820", FindType("CMemE820",table), offsetof(CKernel, mem_E820), 48},
    {"mem_physical_space", u64, offsetof(CKernel, mem_physical_space)},
    {"sys_gdt_ptr", limit_base, offsetof(CKernel, sys_gdt_ptr)},
    {"sys_pci_busses", u16, offsetof(CKernel, sys_pci_busses)},
    {"sys_gdt", gdt, offsetof(CKernel, sys_gdt)},
  };
  const CKernelMember red_boot_fields[]{
    {"jump_and_nop", u8, offsetof(CRedSeaBoot, jump_and_nop), sizeof(CRedSeaBoot::jump_and_nop)},
    {"signature", u8, offsetof(CRedSeaBoot, signature)},
    {"reserved", u8, offsetof(CRedSeaBoot, reserved), sizeof(CRedSeaBoot::reserved)},
    {"drv_offset", i64, offsetof(CRedSeaBoot, drv_offset)},
    {"sects", i64, offsetof(CRedSeaBoot, sects)},
    {"root_clus", i64, offsetof(CRedSeaBoot, root_clus)},
    {"bitmap_sects", i64, offsetof(CRedSeaBoot, bitmap_sects)},
    {"unique_id", i64, offsetof(CRedSeaBoot, unique_id)},
    {"code", u8, offsetof(CRedSeaBoot, code), sizeof(CRedSeaBoot::code)},
    {"signature2", u16, offsetof(CRedSeaBoot, signature2)},
  };
  const CKernelMember fat_boot_fields[]{
    {"jump_and_nop", u8, offsetof(CFAT32Boot, jump_and_nop), sizeof(CFAT32Boot::jump_and_nop)},
    {"oem_name", u8, offsetof(CFAT32Boot, oem_name), sizeof(CFAT32Boot::oem_name)},
    {"bytes_per_sect", u16, offsetof(CFAT32Boot, bytes_per_sect)},
    {"sects_per_clus", u8, offsetof(CFAT32Boot, sects_per_clus)},
    {"reserved_sects", u16, offsetof(CFAT32Boot, reserved_sects)},
    {"copies_of_fat", u8, offsetof(CFAT32Boot, copies_of_fat)},
    {"max_root_dir_entries", u16, offsetof(CFAT32Boot, max_root_dir_entries)},
    {"old_sects_in_drv", u16, offsetof(CFAT32Boot, old_sects_in_drv)},
    {"media_desc", u8, offsetof(CFAT32Boot, media_desc)},
    {"old_sects_per_fat", u16, offsetof(CFAT32Boot, old_sects_per_fat)},
    {"sects_per_track", u16, offsetof(CFAT32Boot, sects_per_track)},
    {"num_heads", u16, offsetof(CFAT32Boot, num_heads)},
    {"hidden_sects", u32, offsetof(CFAT32Boot, hidden_sects)},
    {"sects", u32, offsetof(CFAT32Boot, sects)},
    {"sects_per_fat", u32, offsetof(CFAT32Boot, sects_per_fat)},
    {"flags", u16, offsetof(CFAT32Boot, flags)},
    {"version", u16, offsetof(CFAT32Boot, version)},
    {"root_clus", u32, offsetof(CFAT32Boot, root_clus)},
    {"file_system_info_sect", u16, offsetof(CFAT32Boot, file_system_info_sect)},
    {"backup_boot_sect", u16, offsetof(CFAT32Boot, backup_boot_sect)},
    {"reserved", u8, offsetof(CFAT32Boot, reserved), sizeof(CFAT32Boot::reserved)},
    {"log_drv_num", u8, offsetof(CFAT32Boot, log_drv_num)},
    {"unused", u8, offsetof(CFAT32Boot, unused)},
    {"ext_signature", u8, offsetof(CFAT32Boot, ext_signature)},
    {"serial_num", u32, offsetof(CFAT32Boot, serial_num)},
    {"vol_name", u8, offsetof(CFAT32Boot, vol_name), sizeof(CFAT32Boot::vol_name)},
    {"fat_name", u8, offsetof(CFAT32Boot, fat_name), sizeof(CFAT32Boot::fat_name)},
    {"code", u8, offsetof(CFAT32Boot, code), sizeof(CFAT32Boot::code)},
    {"signature", u16, offsetof(CFAT32Boot, signature)},
  };
  const CKernelMember dir_fields[]{
    {"name",u8,offsetof(CFAT32DirEntry,name),sizeof(CFAT32DirEntry::name)},
    {"attr",u8,offsetof(CFAT32DirEntry,attr)},
    {"NTres",u8,offsetof(CFAT32DirEntry,NTres)},
    {"CrtTimeTenth",u8,offsetof(CFAT32DirEntry,CrtTimeTenth)},
    {"CrtTime",u16,offsetof(CFAT32DirEntry,CrtTime)},
    {"CrtDate",u16,offsetof(CFAT32DirEntry,CrtDate)},
    {"LstAccDate",u16,offsetof(CFAT32DirEntry,LstAccDate)},
    {"clus_hi",u16,offsetof(CFAT32DirEntry,clus_hi)},
    {"WrtTime",u16,offsetof(CFAT32DirEntry,WrtTime)},
    {"WrtDate",u16,offsetof(CFAT32DirEntry,WrtDate)},
    {"clus_lo",u16,offsetof(CFAT32DirEntry,clus_lo)},
    {"size",u32,offsetof(CFAT32DirEntry,size)},
  };
  const CKernelMember long_fields[]{
    {"ord",u8,offsetof(CFAT32DirEntryLong,ord)},
    {"name1",u16,offsetof(CFAT32DirEntryLong,name1),5},
    {"attr",u8,offsetof(CFAT32DirEntryLong,attr)},
    {"type",u8,offsetof(CFAT32DirEntryLong,type)},
    {"xsum",u8,offsetof(CFAT32DirEntryLong,xsum)},
    {"name2",u16,offsetof(CFAT32DirEntryLong,name2),6},
    {"zero",u16,offsetof(CFAT32DirEntryLong,zero)},
    {"name3",u16,offsetof(CFAT32DirEntryLong,name3),2},
  };
  const CKernelMember track_fields[]{
    {"track_info_len",u16,offsetof(CATAPITrack,track_info_len)},
    {"track_lo",u8,offsetof(CATAPITrack,track_lo)},
    {"session_lo",u8,offsetof(CATAPITrack,session_lo)},
    {"reserved",u8,offsetof(CATAPITrack,reserved)},
    {"misc1",u16,offsetof(CATAPITrack,misc1)},
    {"misc2",u8,offsetof(CATAPITrack,misc2)},
    {"track_start",u32,offsetof(CATAPITrack,track_start)},
    {"next_writable",u32,offsetof(CATAPITrack,next_writable)},
    {"free_blks",u32,offsetof(CATAPITrack,free_blks)},
    {"fixed_packet_size",u32,offsetof(CATAPITrack,fixed_packet_size)},
    {"blocking_factor",u32,offsetof(CATAPITrack,blocking_factor)},
    {"track_size",u32,offsetof(CATAPITrack,track_size)},
    {"rzone_end",u32,offsetof(CATAPITrack,rzone_end)},
    {"last_recorded",u32,offsetof(CATAPITrack,last_recorded)},
    {"track_hi",u8,offsetof(CATAPITrack,track_hi)},
    {"session_hi",u8,offsetof(CATAPITrack,session_hi)},
    {"reserved",u16,offsetof(CATAPITrack,reserved2)},
    {"read_compatibility",u32,offsetof(CATAPITrack,read_compatibility)},
    {"next_layer_jmp",u32,offsetof(CATAPITrack,next_layer_jmp)},
    {"last_layer_jmp",u32,offsetof(CATAPITrack,last_layer_jmp)},
  };
  return CmpKernelMembers(*patch,patch_fields) &&
         CmpKernelMembers(*gdt_entry,gdt_entry_fields) &&
         CmpKernelMembers(*gdt,gdt_fields) &&
         CmpKernelMembers(*limit_base,limit_fields) &&
         CmpKernelMembers(*ap,ap_fields) &&
         CmpKernelMembers(*kernel,kernel_fields) &&
         CmpKernelMembers(*red_boot,red_boot_fields) &&
         CmpKernelMembers(*fat_boot,fat_boot_fields) &&
         CmpKernelMembers(*dir,dir_fields) &&
         CmpKernelMembers(*long_dir,long_fields) &&
         CmpKernelMembers(*track,track_fields);
}
