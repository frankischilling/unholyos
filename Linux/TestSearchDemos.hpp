#pragma once

static void VerifySearchDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(160s);
  test.cmd("WinMax;AutoComplete(0);");
  if (test.reference)
    test.upload(fs::absolute("Linux/Fixtures/SearchDemosProbe.HC"),true);
  else
    test.cmd(R"(DocClear(,1);ExeFile("::/Linux/Fixtures/SearchDemosProbe.HC");)");

  test.cmd("SearchDemoPhoneStart;");
  test.wait_text("Search phone data 42");
  const std::string suffix=test.reference ? ".HC.Z" : ".HC";
  test.cmd("ExeFile(\"T:/Demo/PhoneNumWords"+suffix+"\");\"Phone done %d\\n\",6*7;");
  test.wait_text("Phone Num:");
  test.type("2255-227");
  test.key("ret");
  const auto words=test.visible(test.wait_text("2255Cap"));
  for (const auto *entry:{"Ball227","Call227","2255Bar","2255Cap"})
    Check(words.find(entry)!=words.npos,"PhoneNumWords omitted a dictionary match");
  Check(words.find("Zoo")==words.npos,"PhoneNumWords printed a nonmatching word");
  std::ofstream(test.dir/"phone-words.txt")<<words;
  test.key("ret");
  test.wait_text("Phone done 42");
  test.cmd("SearchDemoPhoneEnd;");

  if (test.reference) {
    test.upload(fs::absolute("Demo/DolDoc/UnusedDefine.HC"),false,false);
    test.cmd("SearchDemoScan(cgprobe,FALSE);Free(cgprobe);");
  } else
    test.cmd(R"(SearchDemoScan("T:/Demo/DolDoc/UnusedDefine.HC");)");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("Search define ")!=std::string::npos;
  },"UnusedDefine did not finish",3500);
  test.cmd("SearchDemoMeasure;");
  const std::regex result(R"(Search matches 196608 ([0-9]+) DONE)");
  std::smatch match;
  std::string screen;
  test.wait([&](const auto &cells) {
    screen=test.visible(cells);
    return std::regex_search(screen,match,result);
  },"FileOcc did not report the expected label count",2500);
  Check(screen.find("Search define 15 DONE")!=screen.npos,screen.c_str());
  std::cout<<"FileOcc found 196,608 matches in "<<match[1]<<" us\n";

  test.vm.ResetDeadline(120s);
  test.cmd("DocClear(,1);SearchDemoWordDocStart;ExeFile(\"T:/Demo/WordSearch"+
           suffix+"\");SearchDemoWordDocEnd;");
  test.wait_text("Word search 15 DONE");
  test.cmd("ExeFile(\"T:/Apps/Vocabulary/Load"+suffix+"\");SearchDemoWordsStart;");
  test.cmd("DocClear(,1);");
  test.cmd("U8 *va=RandVocabWord,*vb=RandVocabWord,*vc=RandVocabWord;");
  test.cmd(R"("Vocab sample %s %s %s DONE\n",va,vb,vc;)");
  test.wait_text("Vocab sample XYHQR WJPWR CQRCQ DONE");
  test.cmd("SearchDemoWordsEnd;Cd(\"T:/Home\");");
  test.cmd(R"("Vocab definitions %d DONE\n",!!FileFind(ACD_DEF_FILENAME);)");
  const auto definitions=test.visible(test.wait([&](const auto &cells) {
    return test.visible(cells).find("Vocab definitions 1 DONE")!=std::string::npos ||
           test.visible(cells).find("Vocab definitions 0 DONE")!=std::string::npos;
  },"Could not check dictionary definitions"));
  const bool has_defs=definitions.find("Vocab definitions 1 DONE")!=std::string::npos;
  test.cmd("SearchDemoDictionaryStatus;");
  test.wait_text("Vocab dict 95293 1 DONE");
  test.cmd(R"(Seed(12345);"Vocab real %s DONE\n",RandVocabWord;)");
  test.wait_text("Vocab real Brachioganoid DONE");
  if (has_defs) {
    test.cmd(R"(U8 *vocab_def=ACDDefGet("Brachioganoid");"Vocab def %d DONE\n",!!(vocab_def && *vocab_def);Free(vocab_def);)");
    test.wait_text("Vocab def 1 DONE");
  }
  test.cmd(R"("QUIZ %X %X %X\n",Fs,&sys_focus_task,&Fs->popup_task;)");
  const auto tasks=test.addresses("QUIZ ",{sizeof(CTask),8,8});
  test.cmd("DocClear(,1);ScrnCast(ON,TRUE);");
  test.cmd("Seed(12345);ExeFile(\"T:/Apps/Vocabulary/Run"+suffix+"\");");
  bool missing=false;
  test.wait([&](const auto &cells) {
    const auto visible=test.visible(cells);
    missing=visible.find("Uncompressed dictionary not present.")!=visible.npos;
    return missing || visible.find("Answer:")!=visible.npos;
  },"Vocabulary did not reach the question or dictionary diagnostic",2500);
  if (!missing) {
    Check(has_defs,"Quiz opened without a loaded dictionary");
    const auto question=test.visible(test.wait_text("Answer:"));
    Check(question.find("Brachioganoid:")!=question.npos,"Quiz omitted its seeded question word");
    std::ofstream(test.dir/"vocabulary-question.txt")<<question;
    for (const bool correct:{true,false}) {
      if (!correct) {
        test.cmd("DocClear(,1);Seed(12345);VocabQuiz;");
        test.wait_text("Answer:");
      }
      test.wait([&](const auto &cells) {
        return test.visible(cells).find("2  One of the Brachioganoidei.")!=std::string::npos &&
               test.input_ready(tasks,false);
      },"The seeded quiz did not offer its second answer");
      test.key(correct ? "2" : "1");
      test.wait_text(correct ? "Correct" : "Incorrect");
      test.wait([&](const auto &cells) {
        const auto screen=test.visible(cells);
        // ACDPopUpDef passes a null parent. The viewer takes focus while
        // the quiz can prepare its next question on the original task.
        const auto focus=ReadPhysical<1>(test.vm,tasks[1])[0];
        return focus!=tasks[0] && test.in_memory(focus,sizeof(CTask)) &&
               !ReadPhysical<1>(test.vm,tasks[2])[0] &&
               screen.find("(1) One of the Brachioganoidei.")!=screen.npos;
      },"Vocabulary did not open the answer definition");
      test.snapshot(correct ? "vocabulary-correct" : "vocabulary-incorrect");
      test.key("esc");
      test.wait([&](const auto &cells) {
        const auto screen=test.visible(cells);
        return test.input_ready(tasks,false) && screen.find("(1) One of the")==screen.npos &&
               screen.rfind("Answer:")!=screen.npos &&
               screen.rfind("Answer:")>screen.find(correct ? "Correct" : "Incorrect");
      },"Vocabulary did not return to the next question",600);
      test.key("esc");
      test.cmd(R"("Quiz note %d %d DONE\n",scrncast.snd_head.last->last->ona,scrncast.snd_head.last->ona;)");
      test.wait_text(correct ? "Quiz note 74 0 DONE" : "Quiz note 46 0 DONE");
    }
    std::cout<<"Vocabulary showed both answers, played notes 74 and 46 and opened the definition\n";
  } else
    Check(test.reference,"UnholyOS DVD omitted the uncompressed dictionary");
  test.cmd(R"(ScrnCast(OFF);"Vocab done %d\n",6*7;)");
  test.wait_text("Vocab done 42");
  std::cout<<"WordSearch and Vocabulary loaded and ran unmodified\n";
}
