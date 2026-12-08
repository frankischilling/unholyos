#pragma once

#include <cstring>

constexpr const char *f64_file_demos[]{"F64FileGen.HC","F64FileSort.HC"};

static Bytes CaptureF64DemoFile(CCharacterGraphicsTest &test,std::string_view name)
{
  const std::string file(name);
  test.enter_setup("sfdata=FileRead(\"~/"+file+".Z\",&sfsize);");
  test.cmd("\""+file+R"( %X %X %X\n",sfdata,&sfsize,&sfdata;)");
  auto marker=file;
  marker.replace(marker.find('.'),1,"\\.");
  const auto addr=test.addresses(marker+" ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,addr[1])[0];
  const auto failure="Invalid F64 demo file "+file;
  Check(size && size<=1024 && test.in_memory(addr[0],size),
        failure.c_str());
  auto result=CaptureCompilerMemory(test.vm,test.dir/file,addr[0],size);
  test.enter_setup("Free(sfdata);");
  return result;
}

static std::vector<double> F64DemoText(const Bytes &bytes,std::string_view title)
{
  constexpr uint8_t doc_cursor=5;
  const auto end=bytes.back()==doc_cursor ? bytes.end()-1 : bytes.end();
  std::istringstream input(std::string(bytes.begin(),end));
  std::string line;
  std::getline(input,line);
  Check(line==title,"Unexpected F64 demo document heading");
  std::vector<double> result;
  for (double value;input>>value;)
    result.push_back(value);
  Check(input.eof() && result.size()==10,"Expected ten F64 demo document values");
  return result;
}

static void VerifyF64FileDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *sfbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup(R"(sfbd->max_blk=1023;BlkDevAdd(sfbd,,0,1);HomeSet("B:/");)");
  test.enter_setup("I64 sfsize;U8 *sfdata;");
  test.enter_setup(R"(Cd("T:/Demo/SortFileDemo");)");
  test.cmd(test.reference ?
      R"(ExeFile("F64FileGen.HC.Z");"Generated %d\n",6*7;)" :
      R"(ExeFile("F64FileGen.HC");"Generated %d\n",6*7;)");
  test.wait_text("Generated 42");
  const auto original_bin=CaptureF64DemoFile(test,"DemoUnsortedF64.DATA");
  auto original_text=F64DemoText(CaptureF64DemoFile(test,"DemoUnsortedF64.DD"),
                                 "//This is unsorted.");

  test.cmd(test.reference ?
      R"(DocClear(,1);ExeFile("F64FileSort.HC.Z");"Sorted %d\n",6*7;)" :
      R"(DocClear(,1);ExeFile("F64FileSort.HC");"Sorted %d\n",6*7;)");
  test.wait_text("Sorted 42");
  const auto sorted_bin=CaptureF64DemoFile(test,"DemoSortedF64.DATA");
  const auto sorted_text=F64DemoText(CaptureF64DemoFile(test,"DemoSortedF64.DD"),
                                     "//This is sorted.");

  std::sort(original_text.begin(),original_text.end());
  Check(sorted_text==original_text,"Text sort lost or changed F64 values");
  std::array<double,10> sorted{};
  Check(original_bin.size()==sizeof(sorted) && sorted_bin.size()==sizeof(sorted),
        "Binary sort did not preserve the size of ten F64 values");
  std::memcpy(sorted.data(),original_bin.data(),sizeof(sorted));
  Check(std::all_of(sorted.begin(),sorted.end(),[](double x) {return x>=0 && x<=1;}),
        "Binary file contains values outside the Rand range");
  std::sort(sorted.begin(),sorted.end());
  Check(!std::memcmp(sorted.data(),sorted_bin.data(),sizeof(sorted)),
        "Binary sort changed F64 values or their ordering");
  std::cout<<"Original F64 demos generated and sorted ten values in each file format\n";
}
