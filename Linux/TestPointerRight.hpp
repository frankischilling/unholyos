#pragma once

static void VerifyPointerRight(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *ptrbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("ptrbd->max_blk=511;BlkDevAdd(ptrbd,,0,1);Drv('B');");
  test.enter_setup("U8 *ptrsrc=CAlloc(1024);");
  test.enter_setup(R"(CatPrint(ptrsrc,"I64i PtrProbe(){U16i a[6],*p=a;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"I64i n=2,m=0,addr=p(I64i);a[2]=77;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"a[3]=88;a[4]=99;a[5]=111;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if((n+p)(I64i)==addr+4)m|=1;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if((n-p)(I64i)==4-addr)m|=2;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if(*(n+p)==0x006F00630058004D)m|=4;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if(((n+p)-p)(I64i)==addr+8)m|=8;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if((p-(n+p))(I64i)==-addr-8)m|=16;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if((n+(1+p))(I64i)==addr+6)m|=32;\n");)");
  test.enter_setup(R"(CatPrint(ptrsrc,"if((p+n)-p==2)m|=64;\nreturn m;}\n");)");
  test.enter_setup(R"(FileWrite("PTR.HC",ptrsrc,StrLen(ptrsrc));)");
  test.enter_setup(R"(ExeFile("PTR.HC");)");
  test.enter_setup(R"("Pointer JIT %X\n",PtrProbe;)");
  test.wait_text("Pointer JIT 7F");
  test.enter_setup(R"("Pointer compile %d\n",Cmp("PTR.HC",,"PTR.BIN");)");
  test.wait_text("Pointer compile 0");
  test.enter_setup(R"(Load("PTR.BIN",LDF_SILENT);)");
  test.enter_setup("CHashTable *ptrht=Fs->hash_table;");
  test.enter_setup("I64 ptrexp=HTT_EXPORT_SYS_SYM;");
  test.enter_setup(R"(CHash *ptrprobe=HashFind("PtrProbe",ptrht,ptrexp);)");
  test.enter_setup(R"("Pointer AOT %X\n",Call(HashVal(ptrprobe));)");
  test.wait_text("Pointer AOT 7F");
  std::cout<<"HolyC right-hand pointer arithmetic matched TempleOS in JIT and AOT\n";
}
