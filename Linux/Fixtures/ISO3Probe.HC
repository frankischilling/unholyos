I64 iso3_seen=0;
U0 ISO3ClassRep(U8 *class_name,U8 *d,I64 max_depth=2,Bool fun=FALSE,I64 offset=0)
{
  CISO3Tag *tag=d;
  if (max_depth==3 && !fun && !offset) {
    if (tag->id==5 && !StrCmp(class_name,"CISO3Drv")) iso3_seen|=1;
    if (tag->id==256 && !StrCmp(class_name,"CISO3FileSetDesc")) iso3_seen|=2;
    if (tag->id==261 && !StrCmp(class_name,"CISO3File")) iso3_seen|=4;
    if (tag->id==266 && !StrCmp(class_name,"CISO3FileExt")) iso3_seen|=8;
    if (tag->id==257 && !StrCmp(class_name,"CISO3FileIdDesc")) iso3_seen|=16;
  }
  ISO3Show(d,class_name,max_depth,fun,offset);
}

// Run the supplemental scanners on the scratch DVD's system area.
U0 ISO3Probe(CDrv *dv)
{
  I64 bits=0;
  if (sizeof(CISO1PriDesc)==2048 && sizeof(CISOPriDesc)==2044 &&
      offset(CISO1PriDesc.root_dir_record)==156 &&
      offset(CISOPriDesc.root_dir_record)==152 &&
      offset(CISO1PriDesc.file_structure_version)==881) bits|=1;
  if (offset(CISO1PriDesc.path_table_size)==132 &&
      offset(CISO1PriDesc.type_l_path_table)==140 &&
      offset(CISO1PriDesc.type_m_path_table)==148 &&
      offset(CISO1PriDesc.publisher_id)==318) bits|=2;
  if (sizeof(CISO3Tag)==16 && sizeof(CISO3Date)==12 && sizeof(CISO3LongAD)==16 &&
      sizeof(CISO3ICBTag)==20 && sizeof(CISO3Drv)==512) bits|=4;
  if (sizeof(CISO3FileSetDesc)==512 && sizeof(CISO3FileIdDesc)==38 &&
      sizeof(CISO3File)==176 && sizeof(CISO3FileExt)==216 &&
      offset(CISO3FileExt.alloc_desc)==216) bits|=8;
  if (!ISO3DrvInit(dv,44) && !dv->owning_task) bits|=16;
  if (!ISO3DrvInitDrv(dv,52) && !dv->owning_task) bits|=32;
  if (SupplementalISOInit(dv,60) && dv->root_clus==22 && dv->size==128 &&
      dv->spc==4 && dv->fs_type==FSt_ISO9660) bits|=64;
  if (!dv->owning_task && !dv->bd->owning_task && !dv->data_area &&
      !dv->drv_offset) bits|=128;
  "ISO3 scan %X DONE\n",bits;
}
ISO3Probe(Let2Drv('T'));

U0 ISO3Partition(CDrv *dv)
{
  iso3_seen=0;
  if (ISO3DrvInit(dv,16)) iso3_seen|=32;
  if (!dv->owning_task && !dv->bd->owning_task) iso3_seen|=64;
  if (dv->size==128 && dv->root_clus==22 && dv->fs_type==FSt_ISO9660)
    iso3_seen|=128;
  "ISO3 partition %X DONE\n",iso3_seen;
}
