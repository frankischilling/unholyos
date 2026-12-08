#pragma once

static void VerifyPrimes(CCharacterGraphicsTest &test,std::string_view cpus)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference) {
    test.upload(fs::absolute("Demo/MultiCore/Primes.HC"),false,false);
    test.cmd(R"(DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"Primes returned %d\n",6*7;)");
  } else
    test.cmd(R"(DocClear(,1);ExeFile("::/Demo/MultiCore/Primes.HC");"Primes returned %d\n",6*7;)");

  const auto terminal=test.visible(test.wait_text("Primes returned 42"));
  const std::regex result(R"(CPUs:([0-9]+) PrimeRange:([0-9,]+) PrimeCnt:([0-9,]+) Time:)");
  const std::string cpu_count(cpus);
  const std::array<std::string,4> workers{"1",cpu_count,"1",cpu_count};
  constexpr const char *ranges[]{"100","100","1,000,000","1,000,000"};
  constexpr const char *counts[]{"25","25","78,498","78,498"};
  size_t job=0;
  for (auto it=std::sregex_iterator(terminal.begin(),terminal.end(),result);
       it!=std::sregex_iterator();++it,++job) {
    Check(job<workers.size() && (*it)[1]==workers[job] &&
          (*it)[2]==ranges[job] && (*it)[3]==counts[job],
          "Primes reported an unexpected worker count, range or prime count");
  }
  Check(job==workers.size() && terminal.find("999983 ")!=std::string::npos,
        "Primes omitted a run or the last prime below one million");
  std::cout<<"Primes reported 25 and 78,498 primes with "<<cpus<<" vCPUs\n";
}
