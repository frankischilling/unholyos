U8 *od_data=MAlloc(70001);
I64 od_i,od_kernel_size;
U8 *od_name,*od_kernel=FileRead("T:/0000Boot/0000Kernel.BIN.C",&od_kernel_size);
Bool od_ok=DirMk("B:/IsoSource") && DirMk("B:/IsoSource/Nested") &&
          DirMk("B:/IsoSource/Nested/Deep") && DirMk("B:/IsoBoot");
for (od_i=0;od_i<70001;od_i++)
  od_data[od_i]=od_i*13+7;
od_ok=FileWrite("B:/IsoSource/Large.BIN",od_data,70001) && od_ok;
od_ok=FileWrite("B:/IsoSource/Nested/Deep/Mixed.TXT","nested",6) && od_ok;
od_ok=FileWrite("B:/IsoSource/Nested/Empty.BIN",od_data,0) && od_ok;
for (od_i=0;od_i<51;od_i++) {
  od_name=MStrPrint("B:/IsoSource/DirectoryRecord%02d.TXT",od_i);
  od_ok=FileWrite(od_name,"x",1) && od_ok;
  Free(od_name);
}
od_ok=od_kernel && FileWrite("B:/IsoBoot/Native.BIN",od_kernel,od_kernel_size) && od_ok;
Free(od_data);
I64 od_plain=ISO9660ISO("C:/Ordinary","B:/IsoSource/*");
I64 od_boot=ISO9660ISO("B:/Bootable","B:/IsoBoot/*",NULL,"B:/IsoBoot/Native.BIN");
I64 od_bad=ISO9660ISO("B:/Rejected","B:/IsoBoot/*",NULL,"B:/Missing.BIN");
I64 od_self=ISO9660ISO("B:/IsoSource/Large.BIN","B:/IsoSource/*");
I64 od_size,od_boot_size;
U8 *od_image=FileRead("C:/Ordinary.ISO",&od_size),
   *od_boot_image=FileRead("B:/Bootable.ISO",&od_boot_size);
"ODPLAIN %X %X %X\n",od_image,od_size,Fs;
"ODBOOT %X %X %X\n",od_boot_image,od_boot_size,Fs;
"ODKERNEL %X %X %X\n",od_kernel,od_kernel_size,Fs;
"ODDONE %d\n",od_ok && od_plain>0 && od_boot>0 && !od_bad && !od_self &&
    od_image && od_boot_image &&
    od_plain*DVD_BLK_SIZE==od_size && od_boot*DVD_BLK_SIZE==od_boot_size &&
    od_plain*DVD_BLK_SIZE==Size("C:/Ordinary.ISO","+s") &&
    od_boot*DVD_BLK_SIZE==Size("B:/Bootable.ISO","+s") && !FileFind("B:/Rejected.ISO");
