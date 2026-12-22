#pragma once

static void VerifyFileTemplates(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(260s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/FileExtensionProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/FileExtensionProbe.HC");)");
  const auto ext=test.visible(test.wait_text(" DONE"));
  if (ext.find("File extension FFFF DONE")==ext.npos)
    throw std::runtime_error("File extension mismatch\n"+ext);
  std::cout<<"File extension FFFF DONE\n";
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/FileMaskHeapProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/FileMaskHeapProbe.HC");)");
  const auto heap=test.visible(test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    const auto start=screen.find("File mask heap ");
    return start!=screen.npos && screen.find(" DONE",start)!=screen.npos;
  },"Missing file mask heap result"));
  if (heap.find("File mask heap FFFF DONE")==heap.npos)
    throw std::runtime_error("File mask heap mismatch\n"+heap);
  std::cout<<"File mask heap FFFF DONE\n";
  auto load_template=[&](unsigned number) {
    const auto id=std::to_string(number);
    const auto path="::/Demo/Templates/Util"+id+(test.reference ? ".HC.Z" : ".HC");
    test.cmd("DocClear(,1);ExeFile(\""+path+"\");\"Template loaded %d\\n\","+id+";");
    test.wait_text_at_column("Template loaded "+id,1);
  };
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/FileMaskRetryProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/FileMaskRetryProbe.HC");)");
  const std::regex short_result(R"((^|\n).File masks short 4096 [0-9]+ DONE)");
  const std::regex long_result(R"((^|\n).File masks long 64 [0-9]+ DONE)");
  const auto masks=test.visible(test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    std::smatch end;
    return std::regex_search(screen,short_result) && std::regex_search(screen,end,long_result) &&
           screen.find(test.prompt,end.position()+end.length())!=screen.npos;
  },"File mask retries did not produce the expected matches",1500));
  const std::regex timing(R"(File masks (short|long) ([0-9]+) ([0-9]+) DONE)");
  size_t measured=0;
  for (auto it=std::sregex_iterator(masks.begin(),masks.end(),timing);
       it!=std::sregex_iterator();++it,++measured) {
    Check(measured<2 && (*it)[1].str()==(measured ? "long" : "short") &&
          std::stoul((*it)[2])==(measured ? 64 : 4096),"File mask results differ");
    std::cout<<(*it)[1]<<" file masks took "<<(*it)[3]<<" us\n";
  }
  Check(measured==2,"Missing file mask measurements");

  test.cmd("FileTemplatesMake;");
  test.wait_text_at_column("Template files ready 42",1);
  load_template(1);
  test.cmd(R"(MyUtil("B:/FILES/*;!*.TXT");"First template %d\n",6*7;)");
  const auto links=test.visible(test.wait_text_at_column("First template 42",1));
  std::ofstream(test.dir/"template-links.txt")<<links;
  const auto alpha=links.find("B:/FILES/Alpha.DD");
  const auto beta=links.find("B:/FILES/SUB/Beta.DD.Z");
  Check(beta<alpha && alpha!=links.npos &&
        links.find("Skip.TXT")==links.npos,"Util1 did not filter the recursive file list");
  test.snapshot("template-links");

  test.cmd(R"(HashDel(HashFind("MyUtil",Fs->hash_table,HTT_FUN));)");
  load_template(2);
  test.cmd(R"("Second template %d\n",MyUtil("B:/FILES/*");)");
  const auto counts=test.visible(test.wait_text_at_column("Second template 6",1));
  std::ofstream(test.dir/"template-counts.txt")<<counts;
  Check(counts.find("4:B:/FILES/Alpha.DD")!=counts.npos &&
        counts.find("2:B:/FILES/SUB/Beta.DD.Z")!=counts.npos &&
        counts.find("Skip.TXT")==counts.npos,"Util2 did not process both DolDoc files");
  test.cmd("FileTemplatesCheck;");
  test.wait_text_at_column("Saved templates 1 1 1",1);
  std::cout<<"The original file templates listed both documents and preserved their text\n";
}
