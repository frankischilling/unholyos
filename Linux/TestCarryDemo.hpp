#pragma once

static void VerifyCarryDemo(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CDoc *car_term=DocPut,*car_doc=DocNew;");
  test.enter_setup("car_doc->flags|=DOCF_NO_CURSOR;car_doc->max_entries=8192;");
  test.cmd(test.reference ?
      R"(Fs->put_doc=car_doc;ExeFile2("::/Demo/Carry.HC.Z");Fs->put_doc=car_term;)" :
      R"(Fs->put_doc=car_doc;ExeFile2("::/Demo/Carry.HC");Fs->put_doc=car_term;)");
  test.enter_setup("I64 car_size;U8 *car_text=DocSave(car_doc,&car_size);");
  test.cmd(R"("Carry output %X %X %X\n",car_text,&car_size,&car_text;)");
  const auto addr=test.addresses("Carry output ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,addr[1])[0];
  Check(size && size<=65536 && test.in_memory(addr[0],size),
        "Invalid Carry.HC output buffer");
  const auto bytes=CaptureCompilerMemory(test.vm,test.dir/"carry-output.txt",addr[0],size);
  const std::string actual(bytes.begin(),bytes.end());

  std::ostringstream expected;
  expected<<std::uppercase<<std::hex<<std::setfill('0');
  const auto row=[&](uint64_t high,uint64_t low) {
    expected<<std::setw(16)<<high<<' '<<std::setw(16)<<low<<'\n';
  };
  expected<<"BigCnt\n";
  for (uint64_t high=0,low=0;high<16;) {
    const auto prior=low;
    low+=uint64_t{1}<<58;
    high+=low<prior;
    row(high,low);
  }
  expected<<"Big Shift\n";
  for (uint64_t high=0,low=1;low || high;) {
    high=high<<1 | low>>63;
    low<<=1;
    row(high,low);
  }
  expected<<"Branch\n";
  for (int i=63;i>=0;i--)
    expected<<((uint64_t{0xFFCC3311}>>i)&1);
  expected<<'\n';
  Check(actual==expected.str(),"Carry.HC emitted a different count, shift or branch sequence");
  test.enter_setup("Free(car_text);DocDel(car_doc);");
  std::cout<<"Carry.HC matched 1024 counter rows, 128 shift rows and all 64 branch bits\n";
}
