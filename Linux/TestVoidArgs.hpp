#pragma once

static void VerifyVoidArgs(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.setup_ram_disk("vabd", 'B', 511);
  const auto fixture=fs::path("Linux/Fixtures/VoidArgsProbe.HC");
  test.upload_file("Linux/Fixtures/VoidArgs.PRJ","B:/VA.PRJ");
  if (test.reference)
    test.upload_file(fixture,"B:/VA.HC");
  else
    test.cmd(R"(Copy("T:/Linux/Fixtures/VoidArgsProbe.HC","B:/VA.HC");)");
  test.cmd(R"(DocClear(,1);ExeFile("B:/VA.HC");)");
  const std::string expected="Void args 1234 4321 203 607 801 2";
  test.wait_text(expected);
  test.cmd(R"(DocClear(,1);"VA compile %d\n",Cmp("B:/VA.PRJ",,"B:/VA.BIN");)");
  test.wait_text("VA compile 0");
  test.cmd(R"(DocClear(,1);Load("B:/VA.BIN");)");
  test.wait_text(expected);

  const std::string path="T:/Apps/ToTheFront/Load.HC";
  test.cmd("DocClear(,1);ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  test.wait_text("T:/Apps/ToTheFront>");
  test.cmd(R"(Cd("T:/Home");DocClear(,1);)");
  test.cmd(R"(CHash *vattf=HashFind("ToTheFront",Fs->hash_table,HTT_FUN);)");
  test.cmd(R"("TTF loaded %d\n",!!vattf;)");
  test.wait_text("TTF loaded 1");
  test.cmd("animation_delay=0;firing=FALSE;fire_x=-1;fire_y=-1;");
  test.cmd("I64 vafire=BulletPlot(0,11,13,0);");
  test.cmd(R"("TTF direct %d %d %d %d\n",vafire,firing,fire_x,fire_y;)");
  test.wait_text("TTF direct 1 1 11 13");
  test.cmd("firing=FALSE;fire_x=-1;fire_y=-1;");
  test.cmd("vafire=Line(NULL,12,34,0,18,39,0,&BulletPlot);");
  test.cmd(R"("TTF line %d %d %d %d\n",vafire,firing,fire_x,fire_y;)");
  test.wait_text("TTF line 1 1 18 39");
  test.cmd("move_x=-1;move_y=-1;");
  test.cmd("vafire=Line(NULL,1,2,0,7,5,0,&UnitMovePlot);");
  test.cmd(R"("TTF move %d %d %d\n",vafire,move_x,move_y;)");
  test.wait_text("TTF move 1 7 5");
  test.cmd("6*7;");
  test.wait_text("=42");
  test.snapshot("void-args");
  std::cout<<"Void argument slots and original ToTheFront callbacks passed\n";
}
