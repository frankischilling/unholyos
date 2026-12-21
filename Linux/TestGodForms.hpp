#pragma once

inline void CCharacterGraphicsTest::GodForms(const std::array<uint64_t,3> &mouse,
                                              std::string_view probe)
{
  auto accept_timer = [&](const char *capture_name,const char *prompt="a random num from a timer.") {
    wait_text(prompt);
    const auto screen = visible(wait([&](const Cells &cells) {
      const auto text = visible(cells);
      return text.find("Latch:") != std::string::npos &&
             text.find("OKAY") != text.rfind("OKAY");
    }, "Timer dialog did not show its latch and OKAY button"));
    snapshot(capture_name);
    click_cell(screen.rfind("OKAY"), mouse);
  };
  if (probe=="timer-callbacks") {
    wait_text("Direct timer OKAY");
    accept_timer("direct-timer","Timer footer");
    wait_text("Pick a timestamp");
    accept_timer("pick-timer");
    return;
  }
  if (probe=="god-input") {
    accept_timer("god-input-timer");
    return;
  }
  wait_text("Octave:4");
  snapshot("god-song-settings");
  key("esc");
  accept_timer("god-song-first-timer");
  if (probe=="god-song") {
    wait_text("Octave:4");
    key("home");
    key("spc");
    wait_text("Complex");
    key("home");
    key("down");
    key("down");
    key("esc");
    wait_text("[Complex]");
    key("tab");
    key("spc");
    key("tab");
    key("spc");
    key("tab");
    key("esc");
    accept_timer("god-song-second-timer");
  }
}
