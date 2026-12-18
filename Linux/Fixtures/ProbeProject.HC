// The boot probes pass raw sources to Cmp. Supply their shared declarations
// in a project and leave the original source files intact.
I64 BootProbeProject(U8 *file,U8 *map=NULL,U8 *out=NULL,U8 map_drv=0)
{
  if (!StrNCmp(file,"::/",3)) {
    U8 *alt=MStrPrint("::/Linux/%s.PRJ",file+3);
    if (FileFind(alt)) {
      I64 result=Cmp(alt,map,out,map_drv);
      Free(alt);
      return result;
    }
    Free(alt);
  }
  U8 *name=ExtDft(file,"PRJ.Z");
  U8 *src=MStrPrint("#include \"::/Linux/ProbeHeaders.HH\"\n"
                    "#include \"%s\"\n",name);
  I64 errors=1;
  if (FileWrite("B:/BootProbe.PRJ",src,StrLen(src))) {
    errors=Cmp("B:/BootProbe.PRJ",map,out,map_drv);
    Del("B:/BootProbe.PRJ",,,FALSE);
  }
  Free(src);
  Free(name);
  return errors;
}

#define Cmp BootProbeProject
