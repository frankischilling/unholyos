#pragma once

#include <cstring>

inline constexpr std::string_view flood_fill_output =
    "fill region 48 A1B582AFB5972DE5\n"
    "fill boundary 48 8421AE126C7CED25\n"
    "fill dither 128 B16124DE9090DEA5\n"
    "fill xor 6 BC485F29989517E5\n"
    "fill depth 4 041C8166341270CB 18B09C2E6758C549\n"
    "fill symmetry 6 101D6F5E76191AC5 1CA312FDBF5F72ED\n"
    "fill transform 12 DA390E6207FC8CB5 796135481584641D\n"
    "flood fill 1FF\n";

inline constexpr std::string_view music_precision_output =
    "MP initial 3FF0000000000000 4004000000000000 3FECCCCCCCCCCCCD\n"
    "MP reset 3FF0000000000000 4004000000000000 3FECCCCCCCCCCCCD\n"
    "MP literal 3FD0000000000001 4004000000000000 3FECCCCCCCCCCCCD\n"
    "MP w 4010000000000000\n"
    "MP h 4000000000000000\n"
    "MP q 3FF0000000000000\n"
    "MP e 3FE0000000000000\n"
    "MP s 3FD0000000000001\n"
    "MP wt 4005555555555555\n"
    "MP ht 3FF5555555555555\n"
    "MP qt 3FE5555555555555\n"
    "MP et 3FD5555555555555\n"
    "MP st 3FC5555555555557\n"
    "MP w. 4018000000000000\n"
    "MP h. 4008000000000000\n"
    "MP q. 3FF8000000000000\n"
    "MP e. 3FE8000000000000\n"
    "MP s. 3FD8000000000002\n"
    "MP wt. 4010000000000000\n"
    "MP ht. 4000000000000000\n"
    "MP qt. 3FF0000000000000\n"
    "MP et. 3FE0000000000000\n"
    "MP st. 3FD0000000000001\n"
    "MP w.t 4010000000000000\n"
    "MP h.t 4000000000000000\n"
    "MP q.t 3FF0000000000000\n"
    "MP e.t 3FE0000000000000\n"
    "MP s.t 3FD0000000000001\n"
    "MP qtt 3FDC71C71C71C71C\n"
    "MP stt 3FBC71C71C71C71F\n"
    "MP q.. 4002000000000000\n"
    "MP s.. 3FE2000000000002\n"
    "MP notation 1FF 7FE5555555555555\n"
    "MP play 1 4000214D0214D022 2\n"
    "MP play 2 3FDA065F9A065FA1 2\n"
    "MP play 3 3FF2D2D2D2D2D2D3 2\n"
    "MP play 4 3FEC71C71C71C71D 2\n"
    "MP play 5 3FFBCF1E64E55DB3 2\n"
    "MP play 6 3FFDAFCEA68DE12C 2\n"
    "MP play 7 4000000000000000 2\n"
    "MP beat 3E50000001000000\n"
    "MP clock F\n"
    "MP time 3FEFFFFFFFFFFFFF 3FF8000000000001 4010624DD2F1A9FD\n"
    "MP DONE\n";

inline constexpr std::string_view math_helpers_output =
    "round -21 -20 -30 -20\n"
    "round -20 -20 -20 -20\n"
    "round -19 -10 -20 -20\n"
    "round -10 -10 -10 -10\n"
    "round -9 0 -10 -10\n"
    "round -1 0 -10 -10\n"
    "round 0 0 0 0\n"
    "round 1 0 0 10\n"
    "round 9 0 0 10\n"
    "round 10 10 10 10\n"
    "round 11 10 10 20\n"
    "round 19 10 10 20\n"
    "round 20 20 20 20\n"
    "math integer 903D605CF130C49A 65978B3FBB23DE21\n"
    "math floating 023263F76EC7DF9A\n"
    "math clamp C000000000000000 4008000000000000 3FF4000000000001\n"
    "math reversed 4020000000000000 4008000000000000 4020000000000000\n"
    "math zero 8000000000000000 8000000000000000 8000000000000000\n"
    "math finite C016000000000000 4002000000000001 C008000000000000\n"
    "math nan1 3FF0000000000000 7FF8000000001234 7FF8000000001234\n"
    "math nan2 3FF0000000000000 4008000000000000 3FF0000000000000\n"
    "math infinity 4008000000000000 C008000000000000 4008000000000000\n"
    "math powers 0000000000000000 4058FFFFFFFFFFFE 7FF0000000000000\n"
    "math indirect -10 20\n"
    "Math helpers done\n";

inline constexpr std::string_view sprite_flood_output =
    "sprite flood stream 95BB364C84E33F56\n"
    "sprite flood single 026661834AEEFF05 66901F20C6B79EE1\n"
    "sprite flood F\n";

inline constexpr std::string_view composite_exceptions[]{
    "OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem","OutMem"};
inline constexpr CTextProbe composite_probe{
    "gr-composite","/GrCompositeProbe.HC","/GrCompositeProbe.BIN.Z",
    "Composite heap ","DONE","Composite heap FFF DONE\n",composite_exceptions,true};

inline constexpr CTextProbe blot_probes[]{
    {"blot", "/BlotWordProbe.HC", "", "Transparent blot errors", "Opaque blot errors",
     "Transparent blot errors 0\nGlyph word errors 0\nFlood word errors 0\nOpaque blot errors 0\n",
     {}, true},
    {"blot-order", "/BlotOrderProbe.HC", "", "Blot order ", "DONE",
     "Blot order 0 0 0 0 0 DONE\n", {}, true},
    {"blot-corners", "/BlotCornersProbe.HC", "", "Blot corners ", "DONE",
     "Blot corners 0 DONE\n", {}, true}};

inline constexpr CTextProbe math_probes[]{{"math-helpers", "/MathHelpersProbe.HC",
                                    "/MathHelpersProbe.BIN.Z", "round -21 ",
                                    "Math helpers done", math_helpers_output}};
inline constexpr CTextProbe music_precision_probes[]{
    {"music-precision", "/MusicPrecision.HC", "/MusicPrecision.BIN.Z",
     "MP initial ", "MP DONE", music_precision_output}};
inline constexpr std::string_view waveform_output =
    "WSaw F6CA3FD7003C2305 B051024DD6A03093 16B9595DFE3B3F05 242941C922C21D8E\n"
    "ESaw 694225FA29725D4F D7E4FCFA299D713D E90225FA29725D4F 694225FA29725D4F\n"
    "WFullSaw 1F923FD7003C2305 3DF44450134EF049 A203941113C63005 D598BE45B782038D\n"
    "EFullSaw C7B225FA29725D4F D7E4FCFA299D713D E90225FA29725D4F C7B225FA29725D4F\n"
    "WCaw CC8A3FD7003C2305 807ABC3FC562C5CB 0E3E0BA7E4785E63 9138104E791CD438\n"
    "ECaw 134225FA29725D4F C8A4FCFA299D713D 690225FA29725D4F 134225FA29725D4F\n"
    "WFullCaw 1F923FD7003C2305 3DF44450134EF049 2203941113C63005 5598BE45B782038D\n"
    "EFullCaw C7B225FA29725D4F C8A4FCFA299D713D E90225FA29725D4F C7B225FA29725D4F\n"
    "WTri 3FB23FD7003C2305 BBC74D9C8E65B52D F1F1317325270A8C D11F7326D7B667CF\n"
    "ETri 9DB225FA29725D4F D7E4FCFA299D713D 690225FA29725D4F 9DB225FA29725D4F\n"
    "WFullTri 5E723FD7003C2305 425D13C679C6CD3D 7C2A4BCA0BEDAD33 826C54C130AC19E7\n"
    "EFullTri 9DB225FA29725D4F D7E4FCFA299D713D E90225FA29725D4F 9DB225FA29725D4F\n"
    "Wave direct 3FD0000000000000\n"
    "Waveforms done\n";
inline constexpr CTextProbe doc_song_probes[]{
    {"doc-song", "/DocSongProbe.HC", "", "Doc songs ", "Doc songs ",
     "Doc songs FF\n", {}, true},
    {"song-task-frames","/SongTaskFrames.HC","","Song task frames "," DONE",
     "Song task frames 7F DONE\n",{},true}};

inline constexpr CTextProbe sound_effects_probes[]{
    {"scrncast-flags","/ScrnCastProbe.HC","/ScrnCastProbe.BIN.Z",
     "Capture flags "," DONE","Capture flags 1FF DONE\n"},
    {"sound-effects", "/SoundEffectsProbe.HC", "/SoundEffectsProbe.BIN.Z",
     "Sound effects ", "Sound effects 3F", "Sound effects 3F\n"},
    {"sound-frames","/SoundTaskFrames.HC","/SoundTaskFrames.BIN.Z",
     "Sound frames "," DONE","Sound frames F F 3F 3F DONE\n"},
    {"playback-frames","/PlaybackFrames.HC","/PlaybackFrames.BIN.Z",
     "Playback frames "," DONE","Playback frames FF DONE\n"}};

inline constexpr CTextProbe waveform_probes[]{
    {"waveform", "/WaveformProbe.HC", "/WaveformProbe.BIN.Z", "WSaw ",
     "Waveforms done", waveform_output}};
inline constexpr std::string_view snd_wave_output =
    "PCM 16 1 1 8B98B969C1221560 400F4518B3AA8678\n"
    "PCM 24 2 1 4614BD058BDEA899 400F4518B3AA8678\n"
    "PCM 32 2 1 390C2DEADB4378C9 400F4518B3AA8678\n"
    "PCM 16 1 2 65C63D5BD19468EF 400CB9984349E0E6\n"
    "PCM 24 2 2 D736E761BB3EEE46 400CB9984349E0E6\n"
    "PCM 32 2 2 5118296D3BB2C1C9 400CB9984349E0E6\n"
    "PCM 16 1 3 EB33CBD4718C024D 400F4518B3AA8678\n"
    "PCM 24 2 3 EE927ED1E545B2AF 400F4518B3AA8678\n"
    "PCM 32 2 3 000B1C51DFE8A4BE 400F4518B3AA8678\n"
    "PCM 16 1 4 E59CA37D656F3DC4 400F4518B3AA8678\n"
    "PCM 24 2 4 8ADA44481B53E320 400F4518B3AA8678\n"
    "PCM 32 2 4 E244F5BC72276D4D 400F4518B3AA8678\n"
    "PCM 16 1 5 B4E481CAA3492D6D 400F4518B3AA8678\n"
    "PCM 24 2 5 54AC903BFA908BDD 400F4518B3AA8678\n"
    "PCM 32 2 5 39ADC451438F7485 400F4518B3AA8678\n"
    "PCM state 5 41B1B241637C26A9 3FF0000000000000 41C002C7A0507AB9\n"
    "PCM rate 44100\n"
    "PCM 16 1 1 AAEDD76D26B57D64 400D30B02A830BE0\n"
    "PCM 24 2 1 6A55C8E7235998A9 400D30B02A830BE0\n"
    "PCM 32 2 1 1C6AF28718C24120 400D30B02A830BE0\n"
    "PCM 16 1 2 80C86A8570667425 40172EE6756BD70F\n"
    "PCM 24 2 2 976511CB11F79DE9 40172EE6756BD70F\n"
    "PCM 32 2 2 8A89E9ADDBE85729 40172EE6756BD70F\n"
    "PCM 16 1 3 E8E337FBB00D4FB5 400D30B02A830BDE\n"
    "PCM 24 2 3 31C2963CAB3BB510 400D30B02A830BDE\n"
    "PCM 32 2 3 837C9A02750EF507 400D30B02A830BDE\n"
    "PCM 16 1 4 890A16D7C10DB641 400D30B02A830BE0\n"
    "PCM 24 2 4 945ACC254AAE0EBF 400D30B02A830BE0\n"
    "PCM 32 2 4 B10D4BC423318480 400D30B02A830BE0\n"
    "PCM 16 1 5 2A18F11318056C13 400D30B02A830BE0\n"
    "PCM 24 2 5 D98D45CF4320872E 400D30B02A830BE0\n"
    "PCM 32 2 5 8FAB1B84E2EC596C 400D30B02A830BE0\n"
    "PCM state 5 41B979A1E8B8E985 3FF0000000000000 41A9A3A6669F8390\n"
    "PCM note 13 403D229EC465C8A0 12\n"
    "PCM note 49 406D229EC465C89F 48\n"
    "PCM note 60 407B800000000000 60\n"
    "PCM note 61 407D229EC465C89F 60\n"
    "PCM note 73 408D229EC465C89F 72\n"
    "PCM note 85 409D229EC465C89F 84\n"
    "PCM note 97 40AD229EC465C8A4 97\n"
    "PCM note hash AFDD2CA7CF90B33F\n"
    "PCM done 1F\n";
inline constexpr CTextProbe snd_wave_probes[]{{
    "snd-wave", "/SndWaveProbe.HC", "/SndWaveProbe.BIN.Z",
    "PCM 16 ", "PCM done 1F", snd_wave_output, {}, true},
    {"snd-mix","/SndMixTime.HC","","Mix result ","Mix DONE",
     "Mix result 2EC2D54C82746B37 4008CC320138EE33\n"
     "Mix result 14F476B10ECCE84B 4008CC320138EE01\n"
     "Mix result A209C6CDFB7E4A1D 4008CC320138EE33\n"
     "Mix result 606B7674323A4CBB 4008CC320138E4D1\n"
     "Mix DONE\n",{},true,"B:/SndMixTime.HC"},
    {"snd-round","/SndRoundingProbe.HC","","Level -1 ","DONE",
     "Level -1 2147483647 0 0000000000000000\n"
     "Level 0 2147483647 0 0000000000000000\n"
     "Level 1 -2147483647 0 0000000000000000\n"
     "Ramp 3 0 2147483647 1073741823 400921FB54442D18\n"
     "Ramp 3 1 -2147483646 -1073741823 0000000000000000\n"
     "Ramp 3 2 -2147483646 -1073741823 400921FB54442D18\n"
     "Ramp 3 3 2147483647 1073741823 400921FB54442D18\n"
     "Ramp 3 4 780353096 390176548 401521FB54442D18\n"
     "Ramp 4 0 -2147483647 -1073741823 400921FB54442D18\n"
     "Ramp 4 1 0 0 0000000000000000\n"
     "Ramp 4 2 0 0 0000000000000000\n"
     "Ramp 4 3 -2147483647 -1073741823 400921FB54442D18\n"
     "Ramp 4 4 1463918371 731959185 400121FB54442D18\n"
     "Boundary 2 DD519BA01C821642\n"
     "Boundary 3 3811054B11DAFE32\n"
     "Boundary 4 3AE861E9017B0F25\n"
     "Boundary 5 7AE7C866AFFD1904\n"
     "Noise 3 3 0000000000000000\n"
     "Round 1 1 DONE\n",{},true,"B:/SndRoundingProbe.HC"}};
inline constexpr std::string_view snd_phase_exceptions[]{"OutMem"};
inline constexpr std::string_view snd_file_exceptions[]{"Drv","BlkDev"};
inline constexpr CTextProbe snd_file_probes[]{{
    "snd-file", "/SndFileProbe.HC", "/SndFileProbe.BIN.Z",
    "SND empty ", "SND done",
    "SND empty 0 1\n"
    "SND 1001 2026 A6A8B3F49D08DC18 1\n"
    "SND 1001 2026 B5AEE44F0877DF20 1\n"
    "SND 1001 2026 BE1C4587B90B7385 1\n"
    "SND 1001 2026 506216E5111C8C6B 1\n"
    "SND 1001 2026 8D46A5645C486D63 1\n"
    "SND 1001 2026 9C07B99A7CF88031 1\n"
    "SND done\n", {}, false, "B:/SndFileProbe.HC"},
    {"snd-phase","/SndPhaseProbe.HC","","Phases ","DONE",
     "Phases 3FE0C152382D7366 4002F1A6C638D03F 400090FDAA22168C\n"
     "Offset 3FF121FB54442D18 BFB6FF8D3C144444 400121FB54442D18\n"
     "Snd phase 3F DONE\n",snd_phase_exceptions,true,"B:/SndPhaseProbe.HC"},
    {"snd-file-errors","/SndFileErrors.HC","","SND errors ","DONE",
     "SND errors FF DONE\n",snd_file_exceptions,true,"B:/SndFileErrors.HC"}};
inline constexpr CTextProbe training_input_probes[]{
    {"training-input", "/InputTrainingProbe.HC", "",
     "Training result ", "Training result FF", "Training result FF\n", {}, true}};
inline constexpr CTextProbe file_editor_probes[]{
    {"file-editor", "/FileEditorProbe.HC", "",
     "File editor ", "File editor 1FF", "File editor 1FF\n", {}, true}};
inline constexpr CTextProbe key_map_probes[]{
    {"key-map", "/KeyMapProbe.HC", "", "Key map probe ", "Key map probe FF",
     "Key map probe FF\n", {}, true}};
inline constexpr CTextProbe god_input_probes[]{
    {"god-input", "/GodInputProbe.HC", "", "God input ", "God input ",
     "God input 7F\n", {}, true}};
inline constexpr CTextProbe god_vocabulary_probes[]{
    {"god-vocabulary", "/GodVocabularyProbe.HC", "", "God vocabulary ",
     "God vocabulary checks ",
     "God vocabulary 7569 8FAEDDDD52AF79FD\nGod vocabulary checks FF\n",
     {}, true}};
inline constexpr CTextProbe god_song_probes[]{
    {"god-song", "/GodSongProbe.HC", "", "God song checks ",
     "God song checks ", "God song checks FF\n", {}, true}};
inline constexpr CTextProbe god_bible_probes[]{
    {"god-bible", "/GodBibleProbe.HC", "", "Bible probe ", "Bible probe ",
     "Bible probe FFF 1252\n", {}, true}};
inline constexpr CTextProbe god_doodle_probes[]{
    {"god-doodle", "/GodDoodleProbe.HC", "", "Doodle bitmap ", "Doodle checks ",
     "Doodle bitmap 640 472 302098 C702EBD576E52EC0\nDoodle checks F 646\n", {}, true}};
inline constexpr CTextProbe help_idx_probes[]{
    {"help-idx", "/HelpIdxProbe.HC", "", "Help index checks ", "Help index editor ",
     "Help index checks 3FF\nHelp index editor 1\n", {}, true}};
inline constexpr CTextProbe float_update_probe{
    "float-update", "/FloatUpdateProbe.HC", "", "Float updates ",
    "DONE", "Float updates EEEEEEEEEEEEEEEE EEEEEEEEEEEEEEEE\n"
    "Float chains EEEEEEEE EEEEEEEE DONE\n", {}, true};
inline constexpr CTextProbe extern_frame_probes[]{
    {"extern-frame", "/ExternFrameProbe.HC", "", "Extern frames ",
     "DONE", "Extern frames 1F 1F 1F DONE\n", {}, true},
    {"forward-args", "/ForwardArgs.HC", "", "Forward arguments ",
     "Forward arguments ", "Forward arguments 7 3 1042\n", {}, true},
    {"pointer-sig", "/PointerSig.HC", "", "Pointer signatures ",
     "Pointer signatures ", "Pointer signatures FF\n", {}, true}};
inline constexpr CTextProbe stack_frame_probes[]{
    {"stack-probe", "/StackProbe.HC", "", "Stack report checks ",
     "Stack report checks ", "Stack report checks 7F\n", {}, true},
    {"stack-end", "/StackEndProbe.HC", "", "Stack end ",
     "DONE", "Stack end FF DONE\n", {}, true}};
inline constexpr std::string_view map_writer_exceptions[]{"Drv"};
inline constexpr CTextProbe source_map_probes[]{
    extern_frame_probes[0],extern_frame_probes[1],extern_frame_probes[2],
    {"rank", "/RankProbe.HC", "", "Rank ",
     "DONE", "Rank BEF67A EB0FADC76 BAFEC6D7 BE067A F F DONE\n", {}, true},
    {"argument-frame", "/ArgumentFrameProbe.HC", "", "Argument frame ",
     "DONE", "Argument frame 3FFFF 11111 DONE\n", {}, true},
    {"segment-store", "/SegmentStoreProbe.HC", "", "Segment stores ",
     "DONE", "Segment stores 1B1B1B1B1B1B17 1B1B1B1B1B1B17 DONE\n", {}, true},
    {"asm-local", "/AsmLocalProbe.HC", "", "Assembly locals ",
     "DONE", "Assembly locals 29E77777 29E11111 DONE\n", {}, true},
    {"condition-field", "/ConditionFieldProbe.HC", "", "Condition fields ",
     "DONE", "Condition fields 73F094691B2367F 73F094691B2367F DONE\n", {}, true},
    {"dead-label", "/DeadLabelProbe.HC", "", "Dead labels ",
     "DONE", "Dead labels 3F5E3FF0E320D0 3F5E3FF0E320D0 DONE\n", {}, true},
    {"operator-line", "/OperatorLineProbe.HC", "", "Operator lines ",
     "DONE", "Operator lines 7DFE3D43D4355755 7DFE3D43D4355755 DONE\n", {}, true},
    {"label-flow", "/LabelFlowProbe.HC", "", "Label flow ",
     "DONE", "Label flow 6BFC6FDF1787CB8 6BFC6FDF1787CB8 DONE\n", {}, true},
    {"bit-operand", "/BitOperandProbe.HC", "", "Bit operands ",
     "DONE", "Bit operands FFFFF FFFFF DONE\n", {}, true},
    {"pointer-operand", "/PointerOperandProbe.HC", "", "Pointer operands ",
     "DONE", "Pointer operands 1FFFF 1FFFF DONE\n", {}, true},
    {"left-operand", "/LeftOperandProbe.HC", "", "Left operands ",
     "DONE", "Left operands 1FFFFF 1FFFFF DONE\n", {}, true},
    {"float-store", "/FloatStoreProbe.HC", "", "Float stores ",
     "DONE", "Float stores DB6DB6EFADB6DB6 DB6DB6EFADB6DB6\n"
     "Float operands EB6DB6DB6DB6DB6 EB6DB6DB6DB6DB6 DONE\n", {}, true},
    float_update_probe,
    {"empty-update", "/EmptyUpdateProbe.HC", "", "Empty updates ",
     "DONE", "Empty updates 3F3F 3F3F DONE\n", {}, true},
    {"dec-branch", "/DecBranchProbe.HC", "", "Decrement branches ",
     "DONE", "Decrement branches 1FFF 1FFF DONE\n", {}, true},
    {"float-line", "/FloatLineProbe.HC", "", "Float lines ",
     "DONE", "Float lines 3FE3E3E3E 33E3E3E3E DONE\n", {}, true},
    {"store-line", "/StoreLineProbe.HC", "", "Store lines ",
     "DONE", "Store lines FEFDFFEA3C FEFDFFEA3C DONE\n", {}, true},
    {"word-bit", "/WordBitProbe.HC", "", "Word bits ",
     "DONE", "Word bits FFFFF FFFFF DONE\n", {}, true},
    {"mask-branch", "/MaskBranchProbe.HC", "", "Mask branches ",
     "DONE", "Mask branches FFFFF FFFFF DONE\n", {}, true},
    {"alias-frame", "/AliasFrameProbe.HC", "", "Frame aliases ",
     "DONE", "Frame aliases 7777DD 111111 DONE\n", {}, true},
    {"index-frame", "/IndexFrameProbe.HC", "", "Indexed frame ",
     "DONE", "Indexed frame FFF 111 DONE\n", {}, true},
    {"queue-frame", "/QueueFrameProbe.HC", "", "Queue frame ",
     "DONE", "Queue frame 777 111 DONE\n", {}, true},
    {"sub-reg", "/SubRegProbe.HC", "", "Switch registers ",
     "DONE", "Switch registers FF 3F 1F 1F 3FF 3FF DONE\n", {}, true},
    {"frame-view", "/FrameViewProbe.HC", "", "Frame views ",
     "DONE", "Frame views 1F 7 DONE\n", {}, true},
    {"call-frame", "/CallFrameProbe.HC", "", "Call frame ",
     "DONE", "Call frame 777 111 DONE\n", {}, true},
    {"inline-map", "/InlineMapProbe.HC", "", "Inline lines ",
     "DONE", "Inline lines FFE36A9 FFE36A9 1 DONE\n", {}, true},
    {"fold-line", "/FoldLineProbe.HC", "", "Fold lines ",
     "DONE", "Fold lines 1DBF5D7BFDB6DB6 1DBF5D7BFDB6DB6 DONE\n", {}, true},
    {"switch-map", "/SwitchMapProbe.HC", "", "Switch maps ",
     "DONE", "Switch maps 3F7DF74 3F7DF74 FFF FFF DONE\n", {}, true},
    {"label-line", "/LabelLineProbe.HC", "", "Label lines ",
     "DONE", "Label lines CF7 CF7 DONE\n", {}, true},
    {"branch-line", "/BranchLineProbe.HC", "", "Branch lines ",
     "DONE", "Branch lines D7FA D7FA DONE\n", {}, true},
    {"frame-line", "/FrameLineProbe.HC", "", "Frame maps ",
     "DONE", "Frame maps FFF FFF FFF DONE\n", {}, true},
    {"asm-map-order", "/AsmMapOrderProbe.HC", "", "Assembly map ",
     "DONE", "Assembly map 3F DONE\n", {}, true},
    {"extern-map", "/ExternMapProbe.HC", "", "Joined functions ",
     "DONE", "Joined functions 3F 3F F DONE\n", {}, true},
    {"doc-line-output", "/DocLineOutput.HC", "", "Line output ",
     "DONE", "Line output 3F 4608 4608 589824 DONE\n", {}, true},
    {"map-writer", "/MapFileErrors.HC", "", "Map writer ",
     "DONE", "Map writer 195 94CCB0AF9D9C8EA1 767244 DONE\n", map_writer_exceptions, true},
    {"source-range", "/SourceRangeProbe.HC", "", "Source ranges ",
     "DONE", "Source ranges FFF DONE\n", {}, true},
    {"source-map", "/SourceMapProbe.HC", "", "Source map checks ",
     "Address map editor ", "Source map checks FFF\nAddress map editor 1\n", {}, true},
    {"expression-map", "/ExprMapProbe.HC", "", "Expression JIT ",
     "Expression AOT ", "Expression JIT F\nExpression AOT F\n", {}, true},
    {"funseg-cache", "/FunSegCacheProbe.HC", "", "Function segment cache ",
     "Function segment cache ", "Function segment cache 3F\n", {}, true},
    stack_frame_probes[0],stack_frame_probes[1]};

inline std::span<const CTextProbe> SourceMapProbes(std::string_view mode)
{
  if (mode.starts_with("--source-map"))
    return source_map_probes;
  if (mode.starts_with("--extern-frames"))
    return extern_frame_probes;
  if (mode.starts_with("--stack-frames"))
    return stack_frame_probes;
  if (mode.starts_with("--float-update"))
    return {&float_update_probe,1};
  return {};
}

inline constexpr CTextProbe raw_vga_probes[]{
    {"raw-vga", "/RawVGAProbe.HC", "", "Raw VGA checks ",
     "Raw VGA checks ", "Raw VGA checks FF\n", {}, true},
    {"vga-planes", "/VGAPlanes.HC", "", "VGA planes ", "VGA planes ",
     "VGA planes F\n", {}, true},
    {"vga-overlap", "/VGAOverlapProbe.HC", "", "VGA overlap ", "DONE",
     "VGA overlap F DONE\n", {}, true},
    {"vga-uncached-overlap", "/VGAUncachedOverlapProbe.HC", "", "VGA uncached overlap ", "DONE",
     "VGA uncached overlap F DONE\n", {}, true},
    {"vga-aperture", "/VGAApertureProbe.HC", "", "VGA aperture ", "DONE",
     "VGA aperture F DONE\n", {}, true},
    {"vga-runs", "/VGARunsProbe.HC", "", "VGA runs ", "DONE",
     "VGA runs 7 DONE\n", {}, true}};
inline constexpr CTextProbe raw_report_probes[]{
    {"raw-report", "/RawReportProbe.HC", "", "Raw report checks ",
     "Raw report checks ", "Raw report checks 3F\n", {}, true},
    {"prompt-input", "/PromptInputProbe.HC", "", "Prompt input ", "DONE",
     "Prompt input 7F DONE\n", {}, true},
    {"debug-records", "/DebugRecordsProbe.HC", "", "Debug records ", "DONE",
     "Debug records FF DONE\n", {}, true}};
inline constexpr CTextProbe dictionary_probes[]{
    {"dictionary", "/DictionaryProbe.HC", "", "Dictionary probe ",
     "Dictionary probe 3F", "Dictionary probe 3F\n", {}, true}};

struct CModuleFile
{
  fs::path source;
  const char *guest_name, *evidence_name;
};

inline auto SndFileSources(const fs::path &source)
{
  const auto fixtures=fs::absolute("Linux/Fixtures");
  return std::to_array<CModuleFile>({
      {source/"SndMath.HC","SndMath.HC","snd-math"},
      {source/"SndFile.HC","SndFile.HC","snd-file"},
      {fixtures/"SndWaveRef.HC","SndWaveRef.HC","snd-wave-header"},
      {fixtures/"SndFileRef.HC","SndFileRef.HC","snd-file-header"},
      {fixtures/"SndFileProbe.HC","SndFileProbe.HC","snd-file-probe"},
      {fixtures/"SndPhaseProbe.HC","SndPhaseProbe.HC","snd-phase-probe"},
      {fixtures/"SndFileErrors.HC","SndFileErrors.HC","snd-file-errors"}});
}

enum class CStockStartup { None, Decline, Tour, Install };
enum class CDesktopTest {
  None, Progress, HostDisc, DocGraphics, DocHighlight, DocClipboard, RevFile, DocMacro,
  DocFind, FindWizard, DocRenumAsm, DocUndo, DocPlainToggle, DocRunKey, TourHelp, TourBasics, TourLinks,
  DocWidgetContent, DocWidgetControls, SpriteResourceActions, FileManager,
  DocBorderLabels,
  DocBorderTitle, TerminalFileMenu,
  Debugger, UnhandledException,
  KeyboardShortcuts, KeyboardCallbacks,
  ExtendedASCII, MouseGrid,
  TaskShortcuts, UserTerminal,
  RebootCall, RebootKey, RebootPrompt, DictionaryInstall, DictionaryWriteFailure,
  ScreenCastVideo, MultiProc, SpriteMesh, SpriteCurves, SpriteText, SpriteGeometry,
  SpriteInterpolation, DocSpriteHit, DocSpriteMesh, GrabMouse, SpriteCode,
  DictionaryGenerator, DictionaryGeneratorHolyC,
  MenuDiagnostic, CompilerDiagnostic, CompilerCmpDiagnostic, CompilerWarning,
  CompilerForwardWarning, CompilerHeaderWarning, CompilerLocalWarning,
  CompilerParserWarning,
  ExternImportOption, ExternImportOptionJIT,
  AOTDataHeap, AOTDataHeapInvalid, AOTHeapStaticInit, ArrayCast, MixedChain, TopStatements,
  NativeSourceMap, FileDiff, PersonalMenu
};

inline void CheckAOTDataHeapImage(const Bytes &bin)
{
  Check(bin.size() > BIN_HEADER_SIZE && bin.size() < 8192 &&
            ReadLE(bin, offsetof(CBinFile, bin_signature), 4) == BIN_SIGNATURE_VAL &&
            ReadLE(bin, offsetof(CBinFile, file_size), 8) == bin.size(),
        "Invalid TOSB image for data-heap globals");
  const size_t patch = ReadLE(bin, offsetof(CBinFile, patch_table_offset), 8);
  Check(patch >= BIN_HEADER_SIZE && patch < bin.size(), "Invalid TOSB patch table");
  std::map<std::string, uint64_t> heap_sizes;
  size_t pos = patch;
  while (pos < bin.size() && bin[pos] != IET_END) {
    const auto type = bin[pos++];
    const uint64_t count = ReadLE(bin, pos, 4);
    pos += 4;
    const auto end = std::find(bin.begin() + pos, bin.end(), 0);
    Check(end != bin.end(), "Unterminated TOSB record name");
    const std::string name(bin.begin() + pos, end);
    pos = end - bin.begin() + 1;
    if (IET_REL32_EXPORT <= type && type <= IET_IMM64_EXPORT)
      continue;
    if (type == IET_MAIN)
      continue;
    if (type == IET_ABS_ADDR) {
      Check(count <= (bin.size() - pos) / 4, "Truncated TOSB absolute offsets");
      pos += 4 * count;
      continue;
    }
    Check(type == IET_DATA_HEAP && count >= 2, "Unexpected TOSB heap record");
    const auto size = ReadLE(bin, pos, 8);
    pos += 8;
    Check(heap_sizes.emplace(name, size).second && count <= (bin.size() - pos) / 4,
          "Duplicate or truncated TOSB heap record");
    for (uint64_t i = 0; i < count; i++, pos += 4) {
      const auto rip = ReadLE(bin, pos, 4);
      Check(rip >= 2 && BIN_HEADER_SIZE + rip + 8 <= patch &&
                ReadLE(bin, BIN_HEADER_SIZE + rip - 2, 2) == 0xB848 &&
                ReadLE(bin, BIN_HEADER_SIZE + rip, 8) == 0,
            "Invalid TOSB heap address placeholder");
    }
  }
  Check(pos < bin.size() && heap_sizes == std::map<std::string, uint64_t>{
            {"HeapCounter", 8}, {"HeapSlots", 65536}},
        "TOSB heap records have the wrong names or allocation sizes");
}

inline void CheckSpriteFrames(const Bytes &bytes, size_t frame_size,
                              std::span<const uint32_t> expected)
{
  Check(bytes.size() == expected.size() * frame_size,
        "Incomplete sprite canvas bytes");
  for (size_t frame = 0; frame < expected.size(); frame++) {
    uint32_t hash = 0;
    for (size_t i = 0; i < frame_size; i++)
      hash = 31 * hash + bytes[frame * frame_size + i];
    Check(hash == expected[frame], "Sprite canvas differs from TempleOS");
  }
}

inline void TapGuestKey(CMonitor &vm, std::string_view name,
                        std::chrono::milliseconds hold,
                        std::chrono::milliseconds interval)
{
  vm.Hmp(std::string("sendkey ").append(name)+" "+std::to_string(hold.count()));
  std::this_thread::sleep_for(interval);
}

inline void GuestTextKeys(std::string_view text, auto tap)
{
  for (char ch : text) {
    if (ch >= 'A' && ch <= 'Z')
      tap("shift-" + std::string(1, char(ch + 'a' - 'A')));
    else {
      switch (ch) {
      case '(': tap("shift-9"); break;
      case ')': tap("shift-0"); break;
      case ':': tap("shift-semicolon"); break;
      case ';': tap("semicolon"); break;
      case '?': tap("shift-slash"); break;
      case '@': tap("shift-2"); break;
      case '#': tap("shift-3"); break;
      case '"': tap("shift-apostrophe"); break;
      case '\'': tap("apostrophe"); break;
      case '\\': tap("backslash"); break;
      case '|': tap("shift-backslash"); break;
      case '%': tap("shift-5"); break;
      case '^': tap("shift-6"); break;
      case '!': tap("shift-1"); break;
      case '<': tap("shift-comma"); break;
      case '>': tap("shift-dot"); break;
      case '[': tap("bracket_left"); break;
      case ']': tap("bracket_right"); break;
      case '{': tap("shift-bracket_left"); break;
      case '}': tap("shift-bracket_right"); break;
      case '/': tap("slash"); break;
      case '.': tap("dot"); break;
      case ',': tap("comma"); break;
      case '=': tap("equal"); break;
      case '+': tap("shift-equal"); break;
      case '*': tap("shift-8"); break;
      case '&': tap("shift-7"); break;
      case ' ': tap("spc"); break;
      case '-': tap("minus"); break;
      case '_': tap("shift-minus"); break;
      case '~': tap("shift-grave_accent"); break;
      default: tap(std::string(1, ch)); break;
      }
    }
  }
}

inline void TypeGuestText(CMonitor &vm, std::string_view text, bool quick)
{
  const auto hold = quick ? 4ms : 35ms;
  const auto interval = quick ? 12ms : 65ms;
  GuestTextKeys(text, [&](std::string_view name) {
    TapGuestKey(vm, name, hold, interval);
  });
}

// Emit a complete press and release, including Shift, in the same QMP request.
inline void AppendTerminalKey(std::string &events,std::string_view key)
{
  const bool shift=key.starts_with("shift-");
  auto event=[&](std::string_view name,bool down) {
    if (!events.empty())
      events+=',';
    events+=KeyboardEvent(name,down);
  };
  if (shift) {
    key.remove_prefix(6);
    event("shift",true);
  }
  event(key,true);
  event(key,false);
  if (shift)
    event("shift",false);
}

inline constexpr uint64_t KEYBOARD_MODIFIERS=(1U<<9)|(1U<<10)|(1U<<11);

inline uint64_t CMonitor::TerminalKeyboard()
{
  // Kernel/KGlbls owns kbd for this boot. Its FIFO and modifiers can change.
  if (!terminal_kbd)
    terminal_kbd=ReadBootExport(*this,"kbd");
  return terminal_kbd;
}

// IRQKbd enqueues raw bytes. KbdHndlr removes them as it processes the keys.
struct CKeyboardBatch
{
  CMonitor &vm;
  uint64_t counter,mask,seen;

  CKeyboardBatch(CMonitor &vm,uint64_t kbd):vm(vm)
  {
    const auto fifo=ReadPhysical<1>(vm,kbd+offsetof(CKbdStateGlbls,fifo2))[0];
    Check(fifo,"Missing keyboard FIFO");
    const auto state=ReadPhysical<2>(vm,fifo+offsetof(CFifoU8,mask));
    mask=state[0];
    seen=state[1];
    counter=fifo+offsetof(CFifoU8,in_ptr);
  }

  void Send(const std::string &events,unsigned bytes,std::string_view name,bool consume=false)
  {
    KeyboardEvents(vm,events);
    const auto until=Clock::now()+1600ms;
    for (auto delay=1ms;;delay=std::min(20ms,delay*2)) {
      const auto [in,out]=ReadPhysical<2>(vm,counter);
      if (((in-seen)&mask)>=bytes && (!consume || in==out)) {
        seen=in;
        return;
      }
      if (Clock::now()>=until)
        throw std::runtime_error("Keyboard stopped while typing "+std::string(name));
      std::this_thread::sleep_for(delay);
    }
  }

  unsigned Type(std::string_view label,auto type,bool consume=false)
  {
    // Leave room for a complete key in the PS/2 buffer.
    unsigned pending=0,count=0;
    std::string events;
    auto drain=[&] {
      Send(events,pending,label,consume);
      pending=0;
      events.clear();
    };
    type([&](std::string_view key) {
      // KbdHndlr counts an E0 pair once. The raw FIFO sees both bytes.
      const unsigned codes=key.starts_with("shift-") ? 4 : 2;
      const bool extended=key=="left" || key=="right" || key=="delete";
      const unsigned bytes=codes+(extended ? 2 : 0);
      if (pending+bytes>14)
        drain();
      AppendTerminalKey(events,key);
      count+=codes;
      pending+=bytes;
    });
    if (pending)
      drain();
    return count;
  }
};

inline void TypeTerminalCommand(CMonitor &vm,std::string_view text)
{
  const auto kbd=vm.TerminalKeyboard();
  // HMP can leave Ctrl, Alt or Shift down until its release timer runs.
  // Wait for KbdBuildSC to process the break code before sending text.
  const auto release=Clock::now()+1600ms;
  while (ReadPhysical<1>(vm,kbd+offsetof(CKbdStateGlbls,scan_code))[0]&KEYBOARD_MODIFIERS) {
    Check(Clock::now()<release,"Keyboard modifier stayed down before command");
    std::this_thread::sleep_for(5ms);
  }
  CKeyboardBatch(vm,kbd).Type(text,[&](auto key) { GuestTextKeys(text,key); });
}

inline void TerminalEnter(CMonitor &vm)
{
  KeyboardEvents(vm,KeyboardEvent("ret",true)+","+KeyboardEvent("ret",false));
}

inline void TypeGuestLine(CMonitor &vm,std::string_view text,bool hold_enter=false)
{
  TypeTerminalCommand(vm,text);
  if (hold_enter)
    KeyboardKey(vm,"ret",true);
  else
    TerminalEnter(vm);
}

// QMP can accept a second key before the guest has seen the first release.
// Count KbdHndlr events for both the key and its modifiers.
struct CCommandInput
{
  CMonitor &vm;
  uint64_t focus,counter,count;

  explicit CCommandInput(CMonitor &vm)
      : vm(vm),focus(ReadBootExport(vm,"sys_focus_task")),
        counter(ReadBootExport(vm,"kbd")+offsetof(CKbdStateGlbls,cnt)),
        count(ReadPhysical<1>(vm,counter)[0]) {}

  void Wait(bool prompt) const
  {
    const auto task=ReadPhysical<1>(vm,focus)[0];
    Check(task,"No task has keyboard focus");
    constexpr uint64_t mask=TASKF_IDLE|TASKF_CMD_LINE_PMT;
    const uint64_t ready=TASKF_IDLE|(prompt ? TASKF_CMD_LINE_PMT : 0);
    for (unsigned i=0;i<80;i++) {
      const auto flags=ReadPhysical<1>(vm,task+offsetof(CTask,task_flags),'w')[0];
      if ((flags&mask)==ready)
        return;
      std::this_thread::sleep_for(10ms);
    }
    throw std::runtime_error(prompt ? "CmdLinePmt did not start reading input" :
                                      "GetStr did not start reading input");
  }

  void Tap(std::string_view name)
  {
    Check(vm.Hmp(std::string("sendkey ").append(name)+" 5").find(
              R"("return": "")")!=std::string::npos,"QEMU rejected a keyboard event");
    count+=2*(1+std::count(name.begin(),name.end(),'-'));
    // Updating the Caps Lock LED produces two PS/2 acknowledgments.
    if (name=="caps_lock")
      count+=2;
    // The break code often arrives just after the first poll.
    std::this_thread::sleep_for(6ms);
    WaitCount(name);
  }

  void WaitCount(std::string_view name)
  {
    uint64_t seen;
    const auto until=Clock::now()+1600ms;
    for (auto delay=2ms;;delay=std::min(20ms,delay*2)) {
      seen=ReadPhysical<1>(vm,counter)[0];
      if (seen==count) return;
      if (Clock::now()>=until) break;
      std::this_thread::sleep_for(delay);
    }
    throw std::runtime_error(std::string("After ").append(name)+" expected "+std::to_string(count)+
                             " keyboard events, saw "+std::to_string(seen));
  }

  void Command(std::string_view text)
  {
    Wait(true);
    Send(text,[&](auto key) {
      GuestTextKeys(text,key);
      key("ret"sv);
    });
  }

  void Send(std::string_view label,auto type)
  {
    count+=CKeyboardBatch(vm,vm.TerminalKeyboard()).Type(label,type,true);
    WaitCount(label);
  }
};

// Uses the same QMP input and physical-memory readers as the boot tests.
struct CCharacterGraphicsTest
{
  CMonitor &vm;
  const fs::path &dir;
  const std::string &boot;
  bool reference, tic, breaks, screen_capture, spline, flood_fill, blot;
  bool sprite_flood, music_demo;
  std::span<const CTextProbe> text_probes;
  std::span<const CModuleFile> module_files;
  uint64_t memory_limit;
  std::string_view startup_output;
  CStockStartup stock;
  CDesktopTest desktop;
  uint64_t base = 0;
  const fs::path path = dir / "character-text.bin";
  unsigned probe_number = 0;
  using Cells = std::array<uint32_t, 80 * 60>;
  const bool reference_dictionary = reference && !text_probes.empty() &&
      std::string_view(text_probes.front().name) == "dictionary";
  std::string prompt = reference_dictionary ? "A:/Home>" : "T:/Home>";
  const bool forward_warning = desktop == CDesktopTest::CompilerForwardWarning;
  const bool header_warning = desktop == CDesktopTest::CompilerHeaderWarning;
  const bool local_warning = desktop == CDesktopTest::CompilerLocalWarning;
  const bool parser_warning = desktop == CDesktopTest::CompilerParserWarning;
  const bool compiler_warning = desktop == CDesktopTest::CompilerWarning ||
                                forward_warning || header_warning || local_warning ||
                                parser_warning;
  const bool compiler_probe = desktop == CDesktopTest::CompilerDiagnostic ||
                              desktop == CDesktopTest::CompilerCmpDiagnostic ||
                              compiler_warning;
  const bool extern_import = desktop == CDesktopTest::ExternImportOption ||
                             desktop == CDesktopTest::ExternImportOptionJIT;
  unsigned disc_changes=0,diagnostics=0;
  uint64_t pointer_updates=0,last_pointer=0;
  bool border_input=false;

  bool in_memory(uint64_t addr, uint64_t size) {
    return addr && size <= memory_limit && addr <= memory_limit - size;
  }

  bool widget() const
  {
    return desktop==CDesktopTest::DocWidgetContent || desktop==CDesktopTest::DocWidgetControls;
  }

  void key(std::string_view name, std::chrono::milliseconds hold = 35ms,
           std::chrono::milliseconds interval = 65ms)
  {
    if (!reference && widget() && name=="ctrl-l" && hold==35ms && interval==65ms) {
      CCommandInput(vm).Tap(name);
      return;
    }
    // Each editor probe checks the terminal echo or the resulting document.
    const bool field=(desktop==CDesktopTest::SpriteCode || desktop==CDesktopTest::DocGraphics ||
                      desktop==CDesktopTest::SpriteResourceActions) &&
                     (name=="ret" || name=="tab" || name=="end");
    if (!reference && (field || (verify_editor_input && (name=="ret" || name=="shift-esc")) ||
                       ((widget() || desktop==CDesktopTest::SpriteResourceActions) && name=="down")) &&
        hold==35ms && interval==65ms) {
      std::string events;
      AppendTerminalKey(events,name);
      // Down and End include the E0 prefix on both press and release.
      const unsigned bytes=name=="tab" || name=="ret" ? 2 : 4;
      CKeyboardBatch(vm,vm.TerminalKeyboard()).Send(events,bytes,name,true);
    } else
      TapGuestKey(vm,name,hold,interval);
  }

  void type(std::string_view text, bool command = false)
  {
    if (!reference && (widget() || desktop==CDesktopTest::SpriteCode ||
                       desktop==CDesktopTest::DocGraphics ||
                       desktop==CDesktopTest::SpriteResourceActions))
      TypeTerminalCommand(vm,text);
    else
      TypeGuestText(vm, text, command && !reference);
  }

  void type_command(std::string_view text)
  {
    // Only the command line uses grouped key events. Held keys and
    // shortcuts still go through the normal keyboard path.
    if (reference)
      type(text);
    else
      TypeTerminalCommand(vm,text);
  }

  void command_enter()
  {
    if (!reference)
      TerminalEnter(vm);
    else
      key("ret");
  }

  void raw_cmd(std::string_view text)
  {
    type_command(text);
    command_enter();
  }

  void cmd(std::string_view text)
  {
    // Enter leaves the viewport at the end of a long line. Let WinMgr
    // draw the newline before a terminal command prints its result.
    if (!reference && text.size()+prompt.size()>=78 && text.ends_with(';'))
      raw_cmd("Refresh(2);"+std::string(text));
    else
      raw_cmd(text);
  }

  void capture_cells(Cells &cells) {
    constexpr size_t size = std::tuple_size_v<Cells> * sizeof(Cells::value_type);
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(base) + R"(,"size":)" + std::to_string(size) + R"(,"filename":")" +
               path.string() + R"("}})");
    const auto bytes = FileRead(path);
    Check(bytes.size() == size, "Incomplete character graphics text layer");
    if constexpr (std::endian::native == std::endian::little)
      std::memcpy(cells.data(), bytes.data(), size);
    else
      for (size_t i = 0; i < cells.size(); i++)
        cells[i] = ReadLE(bytes, i * 4, 4);
  }

  Cells capture() {
    Cells cells;
    capture_cells(cells);
    return cells;
  }

  static std::string visible(const Cells &cells) {
    std::string result(cells.size() + cells.size() / 80, ' ');
    auto *out = result.data();
    for (size_t i = 0; i < cells.size(); i++) {
      unsigned char c = cells[i];
      *out++ = c >= 32 && c < 127 ? char(c) : ' ';
      if (i % 80 == 79)
        *out++ = '\n';
    }
    return result;
  }

  // DocRecalc marks the cursor in gr.text_base after drawing the text.
  // visible() adds a newline after each row of 80 cells.
  static bool cursor_after_prompt(const Cells &cells,std::string_view text,
                                  std::string_view result,std::string_view prompt)
  {
    constexpr uint32_t DOCET_BLINK=0x10000000;
    auto pos=text.rfind(result);
    if (pos==text.npos || (pos=text.find(prompt,pos+result.size()))==text.npos)
      return false;
    pos+=prompt.size();
    return pos<text.size() && pos%81<80 && (cells[pos/81*80+pos%81]&DOCET_BLINK);
  }

  void wait_capture(Cells &cells,const char *message,unsigned attempts,unsigned i)
  {
    if (i)
      std::this_thread::sleep_for(30ms);
    if (i==attempts)
      throw std::runtime_error(std::string(message) + "\n" + visible(cells));
    capture_cells(cells);
  }

  Cells wait(auto predicate, const char *message, unsigned attempts = 180) {
    Cells cells{};
    for (unsigned i=0;;i++) {
      wait_capture(cells,message,attempts,i);
      if (predicate(cells))
        return cells;
    }
  }

  Cells wait_text(std::string_view wanted, unsigned attempts = 180) {
    const auto message = "Missing character graphics terminal output " + std::string(wanted);
    return wait([&](const Cells &cells) {
      return visible(cells).find(wanted) != std::string::npos;
    }, message.c_str(), attempts);
  }

  // A popup can move while a frame is being drawn. Match both lines
  // in the same capture before sending a key to that window.
  void wait_text_pair(std::string_view first,std::string_view second) {
    const auto message="Missing text in the same frame: "+std::string(first)+" / "+std::string(second);
    wait([&](const Cells &cells) {
      const auto screen=visible(cells);
      return screen.find(first)!=screen.npos && screen.find(second)!=screen.npos;
    },message.c_str());
  }

  Cells wait_text_at_column(std::string_view wanted, size_t column,
                            const char *error = "Missing terminal text at the expected column",
                            unsigned attempts=180) {
    return wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      for (size_t row = 0; row < 60; row++)
        if (std::string_view(screen).substr(row * 81 + column, 80 - column)
                .starts_with(wanted))
          return true;
      return false;
    }, error, attempts);
  }

  bool verify_editor_input=false;

  bool quick_setup() const
  {
    return !reference && (widget() || desktop==CDesktopTest::TerminalFileMenu ||
                          desktop==CDesktopTest::DocFind || desktop==CDesktopTest::DocRenumAsm ||
                          desktop==CDesktopTest::DocRunKey || desktop==CDesktopTest::UserTerminal);
  }

  void enter_setup(std::string_view line) {
    if (verify_editor_input && line.starts_with("Ed(") && prompt.size()+line.size()<78) {
      prompt_command(line);
      return;
    }
    type_command(line);
    wait_text(line);
    command_enter();
  }

  void refresh_disc()
  {
    // DskChg can still be resetting the drive when the command echoes.
    // A new marker on each swap distinguishes it from an earlier T:/> prompt.
    const auto marker="Disc "+std::to_string(++disc_changes)+" ready ";
    enter_setup("DskChg('T');\""+marker+R"(%C\n",Drv2Let(Fs->cur_dv);)");
    wait_text(marker+"T",400);
  }

  void prompt_command(std::string_view line,bool wait_return=false,size_t column=1)
  {
    // A busy VM can miss a key. Only correct an unsubmitted command.
    auto input=[&](const Cells &cells) {
      auto screen=visible(cells);
      auto pos=screen.rfind(prompt);
      if (pos==std::string::npos || pos%81!=column)
        return std::string("\n");
      pos+=prompt.size();
      auto text=screen.substr(pos,screen.find('\n',pos)-pos);
      text.resize(text.find_last_not_of(' ')+1);
      return text;
    };
    wait([&](const Cells &cells) {return input(cells).empty();},
         "Missing prompt before terminal command");
    type_command(line);
    for (unsigned attempt=0;attempt<2;++attempt) {
      std::string echo;
      // The keyboard FIFO can drain before the terminal redraws. Never
      // erase and retype a prefix that is still growing on screen.
      const auto deadline=Clock::now()+5400ms;
      auto stable=Clock::now();
      for (auto delay=4ms;;delay=std::min(30ms,delay*2)) {
        auto current=input(capture());
        const auto now=Clock::now();
        if (current!=echo) {
          echo=std::move(current);
          stable=now;
        }
        if (echo==line || now>=deadline)
          break;
        if (!reference && !echo.empty() && echo!="\n" && now-stable>=1600ms)
          break;
        std::this_thread::sleep_for(delay);
      }
      if (echo==line) {
        command_enter();
        if (wait_return)
          wait([&](const Cells &cells) {return input(cells).empty();},
               "Command did not return to the terminal prompt");
        return;
      }
      if (attempt || echo=="\n" || echo.size()>line.size() || Clock::now()-stable<450ms)
        break;
      for (size_t j=0;j<echo.size();++j)
        key("backspace");
      wait([&](const Cells &cells) {return input(cells).empty();},
           "Could not erase incomplete terminal command");
      type(line);
    }
    throw std::runtime_error(std::string("Terminal command echo differs from ").append(line)+
                             "\n"+visible(capture()));
  }

  void setup_ram_disk(const std::string &name, char drive, unsigned max_blk,
                      const std::string &after = {}) {
    enter_setup("CBlkDev *" + name + "=BlkDevNextFreeSlot('" + drive + "',BDT_RAM);");
    // BlkDevInit can still be formatting the disk when the command echo appears.
    const auto marker = std::string("RAM") + drive + "=";
    enter_setup(name + "->max_blk=" + std::to_string(max_blk) + ";\"" + marker +
                "%d\\n\",BlkDevAdd(" + name + ",,0,1);" + after);
    wait_text(marker + "1");
  }

  void upload_file(const fs::path &source,const std::string &name)
  {
    cmd("DocClear(,1);");
    upload(source,false,false,true);
    enter_setup("\"File %d\\n\",!!FileWrite(\""+name+"\",cgprobe,"+
                std::to_string(fs::file_size(source))+");Free(cgprobe);");
    wait_text("File 1");
  }

  void snapshot(const char *name) {
    fs::copy_file(path, dir / (std::string(name) + ".bin"),
                  fs::copy_options::overwrite_existing);
    vm.Command(R"({"execute":"screendump","arguments":{"filename":")" +
               (dir / (std::string(name) + ".ppm")).string() + R"("}})");
  }

  bool input_ready(const std::array<uint64_t, 3> &tasks, bool popup,
                   uint64_t waiting=TASKF_AWAITING_MSG) {
    const auto [owner, focus_slot, popup_slot] = tasks;
    // The stock reference run supplies only the visible prompts.
    if (!owner)
      return true;
    const auto child = ReadPhysical<1>(vm, popup_slot)[0];
    const auto task = popup ? child : owner;
    if ((!popup && child) || !in_memory(task, sizeof(CTask)) ||
        ReadPhysical<1>(vm, focus_slot)[0] != task)
      return false;
    return (ReadPhysical<1>(vm, task + offsetof(CTask, task_flags))[0] &
            waiting) == waiting;
  }

  void training_input(std::array<uint64_t, 3> tasks = {}) {
    auto dismiss = [&](std::string_view prompt_text) {
      wait([&](const Cells &cells) {
        return visible(cells).find(prompt_text) != std::string::npos && input_ready(tasks, true);
      }, "Training popup did not take keyboard focus");
      key("spc");
      wait([&](const Cells &cells) {
        return visible(cells).find(prompt_text) == std::string::npos && input_ready(tasks, false);
      }, "Training task did not regain keyboard focus");
    };
    const auto training = visible(wait_text("Training string"));
    Check(training.find("Training output 27") != std::string::npos,
          "InPrint did not format the training message");
    key("x");
    dismiss("Press the <f> key.");
    key("f");
    key("g");
    Check(visible(wait_text("Training key")).find("fg") != std::string::npos,
          "InGetStr did not echo the requested characters");
    key("x");
    dismiss("Press the <F1> key");
    key("f1");
    wait_text("Training choice");
    key("x");
    dismiss("Press <a>, <b> or <c>.");
    key("b");
    wait_text("Training until key");
    key("right");
    wait_text("Training until char");
    key("d");
    wait_text("Training view");
    key("esc");
    wait_text("Training result FF");
  }

  void file_editor() {
    wait_text("EditorSave");
    key("end");
    key("q");
    wait_text("EditorSaveq");
    key("esc");
    wait_text("Editor canceled write test");
    wait_text("EditorSaveq");
    key("end");
    key("w");
    wait_text("EditorSaveqw");
    key("shift-esc");
    wait_text("Open editor help");
    key("spc");
    wait_text("Keyboard Ctrls");
    key("shift-esc");
    wait_text("Open editor help");
    key("shift-esc");
    wait_text("Not Text File");
    key("shift-esc");
    wait_text("File editor 1FF");
  }

  void dictionary_keys() {
    type("Albatros");
    wait_text("'0' Albatross");
    key("ctrl-shift-0");
    wait_text("A web-footed bird");
    snapshot("dictionary-definition");
    key("shift-esc");
    wait([&](const Cells &cells) {
      auto screen = visible(cells);
      return screen.find("A web-footed bird") == std::string::npos &&
             screen.find(prompt + "Albatros") != std::string::npos;
    }, "The dictionary definition did not close");
    // Refresh the completion from the terminal after its focus returns.
    key("backspace");
    wait_text("Word:Albatro ");
    key("s");
    wait_text("Word:Albatros ");
    wait_text("'0' Albatross");
    key("ctrl-0");
    wait_text(prompt + "Albatross");
    snapshot("dictionary-completion");
    for (size_t i = 0; i < std::string_view("Albatross").size(); ++i)
      key("backspace");
    wait_text("AutoComplete is in StandBy");
    cmd(R"(Ed("DN:Albatross,1");0;)");
    wait_text("A web-footed bird");
    snapshot("dictionary-link");
    key("shift-esc");
  }

  std::array<uint64_t, 3> addresses(std::string_view marker,
                       std::array<uint64_t, 3> sizes = {8, 8, 8},
                       unsigned attempts = 180) {
    const std::regex pattern(std::string(marker) +
                             "([0-9A-Fa-f]+) ([0-9A-Fa-f]+) ([0-9A-Fa-f]+)");
    std::smatch match;
    std::string screen;
    wait([&](const Cells &cells) {
      screen = visible(cells);
      return std::regex_search(screen, match, pattern);
    }, "Missing graphics runtime addresses", attempts);
    std::array<uint64_t, 3> result{};
    for (size_t i = 0; i < result.size(); i++) {
      result[i] = std::stoull(match[i + 1].str(), nullptr, 16);
      Check(in_memory(result[i], sizes[i]), "Invalid graphics runtime address");
    }
    return result;
  }

  bool quick_pointer() const {
    // Only the measured graphics and file tests use shorter mouse waits.
    return !reference && (border_input || tic || spline || desktop == CDesktopTest::SpriteCode ||
                          desktop == CDesktopTest::SpriteResourceActions ||
                          desktop == CDesktopTest::DocGraphics ||
                          desktop == CDesktopTest::FileManager ||
                          quick_setup());
  }

  void settle_pointer(std::chrono::milliseconds limit)
  {
    if (!quick_pointer()) {
      std::this_thread::sleep_for(limit);
      return;
    }
    // WinMgrSleep pumps messages before WinMsUpdate. Wait for the next
    // complete refresh, with the original pause as a bound during drags.
    if (!pointer_updates)
      pointer_updates=ReadBootExport(vm,"winmgr")+offsetof(CWinMgrGlbls,updates);
    const auto first=ReadPhysical<1>(vm,pointer_updates)[0];
    const auto until=Clock::now()+limit;
    do {
      std::this_thread::sleep_for(8ms);
      if (ReadPhysical<1>(vm,pointer_updates)[0]-first>=2)
        return;
    } while (Clock::now()<until);
  }

  // WinQueIPMsgs copies the mouse state after posting the input messages.
  uint64_t sampled_pointer()
  {
    if (!last_pointer)
      last_pointer=ReadBootExport(vm,"ms_last");
    return last_pointer;
  }

  void move_pointer(int64_t x, int64_t y, const std::array<uint64_t, 3> &mouse,
                    int64_t tolerance = 1) {
    static_assert(offsetof(CMsStateGlbls,pos)==0 && offsetof(CMsStateGlbls,timestamp)==128);
    constexpr auto stamp=offsetof(CMsStateGlbls,timestamp)/sizeof(uint64_t);
    static_assert(offsetof(CMsStateGlbls,lb)==160 && offsetof(CMsStateGlbls,rb)==161);
    constexpr auto buttons=offsetof(CMsStateGlbls,lb)/sizeof(uint64_t);
    auto coords=ReadPhysical<buttons+1>(vm,mouse[0]);
    const auto deadline=Clock::now()+90*75ms;
    for (unsigned i=0;i<90 && Clock::now()<deadline;i++) {
      auto dx = x - int64_t(coords[0]), dy = y - int64_t(coords[1]);
      if (std::abs(dx) <= tolerance && std::abs(dy) <= tolerance) {
        if (quick_pointer() && !(coords[buttons]&0xFFFF)) {
          const auto last=sampled_pointer();
          const auto until=Clock::now()+100ms;
          do {
            auto xy=ReadPhysical<2>(vm,last);
            if (xy[0]==coords[0] && xy[1]==coords[1])
              break;
            std::this_thread::sleep_for(5ms);
          } while (Clock::now()<until);
        } else
          settle_pointer(100ms);
        coords=ReadPhysical<buttons+1>(vm,mouse[0]);
        if (std::abs(x - int64_t(coords[0])) <= tolerance &&
            std::abs(y - int64_t(coords[1])) <= tolerance)
          return;
        continue;
      }
      // Two PS/2 counts move one pixel. Keep each axis within the
      // signed nine-bit range and preserve the finer steps during drags.
      const int64_t step=quick_pointer() && !(coords[buttons]&0xFFFF) ? 120 : 40;
      MouseMove(vm,std::clamp(dx,-step,step)*2,std::clamp(dy,-step,step)*2);
      // WinMsUpdate publishes the packet timestamp even when the grid
      // snaps back to the same pixel. Avoid sending the same delta twice
      // while a slow window manager still has a relative move pending.
      const auto previous=coords[stamp];
      const auto interval=quick_pointer() ? 15ms : 75ms;
      for (auto elapsed=0ms;elapsed<450ms;elapsed+=interval) {
        std::this_thread::sleep_for(interval);
        coords=ReadPhysical<buttons+1>(vm,mouse[0]);
        if (coords[stamp]!=previous)
          break;
      }
    }
    throw std::runtime_error("Mouse did not reach " + std::to_string(x) + "," +
                             std::to_string(y) + " from " + std::to_string(int64_t(coords[0])) +
                             "," + std::to_string(int64_t(coords[1])));
  }

  void pointer_button(bool down, const std::array<uint64_t, 3> &mouse,
                      bool right = false) {
    MouseButton(vm, right ? "right" : "left", down);
    const auto interval=quick_pointer()?5ms:25ms;
    auto attempts=2500ms/interval;
    while (bool(ReadPhysical<1>(vm, mouse[right ? 2 : 1], 'b')[0]) != down && --attempts)
      std::this_thread::sleep_for(interval);
    if (!attempts) {
      const auto pos = ReadPhysical<2>(vm, mouse[0]);
      const auto button = right ? "right" : "left";
      const auto action = down ? "press" : "release";
      std::ostringstream error;
      error << "Missing " << button << " button " << action << " at "
            << int64_t(pos[0]) << ',' << int64_t(pos[1]);
      if (!reference) {
        const auto hard = ReadBootExport(vm,"ms_hard");
        const auto buttons =
            ReadPhysical<2>(vm, hard + offsetof(CMsHardStateGlbls, bttns), 'b');
        const auto queues =
            ReadPhysical<2>(vm, hard + offsetof(CMsHardStateGlbls, fifo));
        error << ", hardware buttons " << buttons[0] << ',' << buttons[1];
        for (auto queue : queues) {
          if (!in_memory(queue, sizeof(CFifoU8)))
            continue;
          const auto fifo = ReadPhysical<4>(vm, queue);
          error << ", FIFO in " << fifo[2] << " out " << fifo[3];
        }
      }
      throw std::runtime_error(error.str());
    }
    if (border_input) {
      // WinMsUpdate publishes the button before WinMgrInput handles it.
      // WinQueIPMsgs copies the state on the next trip through WinMgrSleep.
      const auto last=sampled_pointer();
      const auto at=ReadPhysical<2>(vm,mouse[0]);
      constexpr auto buttons=offsetof(CMsStateGlbls,lb)/sizeof(uint64_t);
      const auto mask=right?0xff00U:0xffU;
      const auto until=Clock::now()+2500ms;
      do {
        const auto point=ReadPhysical<buttons+1>(vm,last);
        if (point[0]==at[0] && point[1]==at[1] && bool(point[buttons]&mask)==down)
          return;
        std::this_thread::sleep_for(5ms);
      } while (Clock::now()<until);
      throw std::runtime_error(down?"WinMgr missed the border press":"WinMgr missed the border release");
    }
    if (down || !quick_pointer()) {
      settle_pointer(down ? 180ms : 400ms);
      return;
    }
    // WinQueButton can defer the release until the double-click window
    // closes. Leave time for the receiving task to handle its message.
    static_assert(offsetof(CMsStateGlbls, left_dbl_time) == 144 &&
                  offsetof(CMsStateGlbls, right_dbl_time) == 152);
    const auto state = mouse[0] - offsetof(CMsStateGlbls, pos);
    const auto deadline = state + (right ? offsetof(CMsStateGlbls, right_dbl_time)
                                        : offsetof(CMsStateGlbls, left_dbl_time));
    const auto last=sampled_pointer()+(right ? offsetof(CMsStateGlbls,rb)
                                             : offsetof(CMsStateGlbls,lb));
    const auto released=Clock::now()+100ms;
    while (ReadPhysical<1>(vm,last,'b')[0] && Clock::now()<released)
      std::this_thread::sleep_for(5ms);
    const auto until=Clock::now()+400ms;
    while (ReadPhysical<1>(vm,deadline)[0] && Clock::now()<until)
      std::this_thread::sleep_for(12ms);
    settle_pointer(100ms);
  }

  void click_pixel(int64_t x, int64_t y, const std::array<uint64_t, 3> &mouse,
                   bool right = false) {
    move_pointer(x, y, mouse);
    pointer_button(true, mouse, right);
    pointer_button(false, mouse, right);
  }

  void click_cell(size_t index, const std::array<uint64_t, 3> &mouse) {
    Check(index<81*60 && index%81<80,"Missing or invalid mouse target in text layer");
    click_pixel((index % 81) * 8 + 4, (index / 81) * 8 + 4, mouse);
  }

  // The popup can span two screen captures. Its footer lines up with
  // the command column, so a partial PolyPoint cannot stand in for Point.
  static size_t sprite_menu_cell(std::string_view screen, std::string_view menu,
                                 std::string_view label) {
    const auto header = screen.find(menu);
    const auto footer = screen.find("Right-Click to get back to this menu.", header);
    if (footer == screen.npos)
      return screen.npos;
    const auto col = footer % 81;
    for (auto row = header / 81 + 1; row < footer / 81; ++row) {
      const auto start = row * 81 + col;
      const auto cell = screen.substr(start, label.size() + 1);
      if (cell.size() > label.size() && cell.starts_with(label) && cell.back() == ' ')
        return start;
    }
    return screen.npos;
  }

  void click_sprite_menu(std::string_view menu, std::string_view label,
                         const std::array<uint64_t, 3> &mouse) {
    size_t pos = std::string::npos;
    const auto failure = "Missing " + std::string(menu) + " item " + std::string(label);
    wait(
        [&](const Cells &cells) {
          pos = sprite_menu_cell(visible(cells), menu, label);
          return pos != std::string::npos;
        },
        failure.c_str());
    click_cell(pos, mouse);
  }

  void click_link(std::string_view label,const std::array<uint64_t,3> &mouse) {
    // HelpIndex can move while its popup opens. Check the link again
    // after moving the pointer, before sending either button event.
    for (unsigned i=0;i<5;i++) {
      const auto index=visible(wait_text(label)).find(label);
      const auto center=index+label.size()/2;
      move_pointer((center%81)*8+4,(center/81)*8+4,mouse);
      if (visible(capture()).compare(index,label.size(),label)==0) {
        pointer_button(true,mouse);
        pointer_button(false,mouse);
        return;
      }
    }
    throw std::runtime_error("Moving HelpIndex link "+std::string(label));
  }

  void pane_links() {
    cmd(R"("ACM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
    const auto mouse = addresses("ACM ", {16, 1, 1});
    wait_text("AutoComplete is in StandBy");
    click_link("System Keys Quick Guide",mouse);
    wait_text("Keyboard Ctrls");
    snapshot("pane-help");
    vm.ResetDeadline(120s);
    click_link("Key Map",mouse);
    wait(
        [&](const Cells &cells) {
          return visible(cells).find("KeyMap Completed.") != std::string::npos;
        },
        "The Key Map macro did not finish", 2900);
    snapshot("pane-key-map");
    key("shift-esc");
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("Keyboard Ctrls") != std::string::npos &&
                 screen.find("KeyMap Completed.") == std::string::npos;
        },
        "Closing Key Map did not return to HelpIndex");
    key("shift-esc");
    wait(
        [&](const Cells &cells) {
          const auto screen = visible(cells);
          return screen.find("AutoComplete is in StandBy") !=
                     std::string::npos &&
                 screen.find("Keyboard Ctrls") == std::string::npos;
        },
        "Closing HelpIndex did not return to StandBy");
    std::cout
        << "The StandBy link opened HelpIndex and its Key Map macro ran\n";
  }

  Cells wait_compiler_exception(std::string_view dir_prompt) {
    return wait([&](const Cells &cells) {
      const auto screen = visible(cells);
      const auto exception = screen.find("Except:Compiler");
      return exception != std::string::npos &&
             screen.find(dir_prompt, exception) != std::string::npos;
    }, "The terminal did not return after its Compiler exception");
  }

  // Kernel/KExcept.HC saves eight addresses and prints six %P links.
  static void CheckCompilerCallers(std::string_view doc,const std::array<const char *,6> &names,
                                   std::string_view next_command) {
    auto pos=doc.find("Except:Compiler:");
    Check(pos!=doc.npos,"Missing compiler exception");
    const auto end=doc.find('\n',pos);
    Check(end!=doc.npos,"Unterminated compiler exception");
    for (const auto *name:names) {
      pos=doc.find("$LK,\"",pos);
      if (pos>=end || !doc.substr(pos+5).starts_with(std::string(name)+"+0x"))
        throw std::runtime_error("Wrong caller link in the compiler exception for "+std::string(name));
      pos=doc.find("\",A=\"AD:0x",pos);
      Check(pos<end,"Missing address in the compiler exception");
    }
    Check(doc.find("$LK,\"",pos)>=end,"Extra caller link in the compiler exception");
    Check(doc.find(next_command,end)!=doc.npos,"Missing prompt after the compiler exception");
  }

  void CheckPromptCompiler() {
    cmd("CCmpCtrl *before_prompt=Fs->last_cc;");
    cmd("NoSuchParserName; // undefined statement");
    wait_compiler_exception("A:/>");
    cmd(R"("Queue %d\n",Fs->last_cc->last==before_prompt;)");
    wait_text("Queue 1");
    const auto doc=save_diagnostic("compiler-prompt.bin");
    Check(doc.find(R"(Undefined identifier at ";")")!=doc.npos,
          "Missing undefined identifier diagnostic or lookahead token");
    CheckCompilerCallers(doc,{"&LexExcept","PrsStmt","&LexStmt2Bin","&ExeCmdLine",
                              "&UserTaskCont","&UserCmdLine"},"A:/>$PT$\"Queue %d");
  }

  std::string save_diagnostic(const char *filename, bool clear = false,
                              const char *doc = "DocPut",
                              const char *marker = "DGP ") {
    cmd(std::string("dout=DocSave(") + doc + ",&dsz);");
    if (clear)
      cmd("DocClear(,1);");
    // The preceding frame can still show the address of an earlier, freed copy.
    const auto request=std::string(marker)+std::to_string(++diagnostics)+" ";
    // A compiler error link can scroll the first few columns off screen.
    cmd(std::string("\"        ")+request+R"(%X %X %X\n",dout,&dsz,&dout;)");
    const auto fields=addresses(request,{1,8,8});
    Check(ReadPhysical<1>(vm,fields[2])[0]==fields[0],"Diagnostic document changed");
    const auto size = ReadPhysical<1>(vm, fields[1])[0];
    Check(size && in_memory(fields[0], size), "Invalid diagnostic document size");
    const auto output = dir / filename;
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(fields[0]) + R"(,"size":)" + std::to_string(size) +
               R"(,"filename":")" + output.string() + R"("}})");
    cmd("Free(dout);");
    return ReadText(output);
  }

  void prepare_graphics_upload()
  {
    constexpr char setup[]="WinMax;AutoComplete(0);";
    if (reference) {
      type(setup);
      key("ret");
      return;
    }
    // Once can print the answer to its last question before the terminal
    // is ready. Wait for the active prompt on both sides of WinMax.
    const auto focus=ReadBootExport(vm,"sys_focus_task");
    const auto ready=[&] {
      const auto task=ReadPhysical<1>(vm,focus)[0];
      if (!in_memory(task,sizeof(CTask)))
        return false;
      const auto flags=ReadPhysical<1>(vm,task+offsetof(CTask,task_flags))[0];
      constexpr uint64_t mask=TASKF_IDLE|TASKF_CMD_LINE_PMT;
      return (flags&mask)==mask;
    };
    wait([&](const Cells &) {return ready();},"Waiting for the graphics terminal");
    enter_setup(setup);
    wait([&](const Cells &cells) {
      const auto text=visible(cells);
      const auto pos=text.rfind(setup);
      return pos!=text.npos && text.find("/Home>",pos)!=text.npos && ready();
    },"WinMax did not return to the prompt before the graphics upload");
  }

  void upload(const fs::path &source, bool clear = false,
                    bool execute = true, bool confirm_input = false) {
    auto expected = FileRead(source);
    Check(!expected.empty() && expected.size() <= 64 * 1024,
          "Reference transfer must contain at most 64 KiB");
    const size_t allocation = (expected.size() + 1 + 4095) & ~size_t(4095);
    auto send=[&](std::string_view line) {
      // Wait for the command echo before submitting transfer setup on the
      // rewrite. The stock DVD keeps its original keyboard intervals.
      if (confirm_input && !reference)
        enter_setup(line);
      else
        cmd(line);
    };
    // Print the address in the allocation command. A syntax error must
    // never leave a second command printing the previous freed pointer.
    const std::string variable=probe_number ? "cgprobe" : "U8 *cgprobe";
    const auto marker="CGPROBE:"+std::to_string(++probe_number)+":";
    // After a long file command the stock terminal can still be scrolled
    // a few columns to the right. Keep the complete address marker visible.
    send(variable+"=CAlloc("+std::to_string(allocation)+");\""+(reference?"        ":"")+marker+
         R"(%X:END\n",cgprobe;)");
    const std::regex pattern(marker+"([0-9A-Fa-f]+):END");
    std::smatch match;
    std::string screen;
    wait([&](const Cells &cells) {
      screen = visible(cells);
      return std::regex_search(screen, match, pattern);
    }, "Missing reference probe buffer address");
    auto addr = std::stoull(match[1].str(), nullptr, 16);
    Check(in_memory(addr, allocation), "Invalid reference probe buffer");
    char payload[] = "/tmp/unholyos-character-probe-XXXXXX";
    int fd = mkstemp(payload);
    Check(fd >= 0, "Cannot create reference probe transfer file");
    close(fd);
    fs::copy_file(source, payload, fs::copy_options::overwrite_existing);
    std::ostringstream restore;
    restore << "restore " << payload << " binary 0x" << std::hex << addr;
    const auto target="target remote "+vm.GdbSocketPath();
    auto child = fork();
    Check(child >= 0, "Cannot start GDB");
    if (child == 0) {
      execlp("gdb", "gdb", "-q", "-nx", "-batch", "-ex",
             target.c_str(), "-ex", restore.str().c_str(),
             "-ex", "detach", static_cast<char *>(nullptr));
      perror("gdb");
      _exit(127);
    }
    int status;
    pid_t done;
    do
      done = waitpid(child, &status, 0);
    while (done < 0 && errno == EINTR);
    fs::remove(payload);
    Check(done == child && WIFEXITED(status) && WEXITSTATUS(status) == 0,
          "GDB could not restore the reference probe");
    auto uploaded = dir / (source.stem().string() + "-uploaded.bin");
    vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
               std::to_string(addr) + R"(,"size":)" +
               std::to_string(expected.size() + 1) + R"(,"filename":")" +
               uploaded.string() + R"("}})");
    expected.push_back(0);
    Check(FileRead(uploaded) == expected,
          "Reference transfer changed payload bytes");
    if (execute)
      send(clear ? "DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"
                : "ExePutS(cgprobe);Free(cgprobe);");
  }

  void WaitDesktop(std::string_view initial_prompt,bool ram_boot=false,
                   bool optional_tour=false);
  void RunDesktop(std::string_view initial_prompt="T:/Home>");
  void RunDebuggerSession(bool demo=false, unsigned crash_cpus=0);
  void RunNativeSourceMap();
  void RunTourHelp();
  void RunTourBasics(bool hard_drive=false);
  void PrepareTourPrograms();
  void RunTourPrograms(bool macros);
  void RunTourSource();
  void TourOkay(uint64_t focus,std::string_view line={},unsigned attempts=180);
  void RunTourChapter(int chapter);
  void RunTourLinks();
  void StartDocWidgetTest();
  void SelectDocWidget(unsigned row)
  {
    wait_text("Text Widgets Menu");
    if (reference) {
      for (unsigned i=0;i<row;i++)
        key("down");
    } else {
      CCommandInput input(vm);
      for (unsigned i=0;i<row;i++)
        input.Tap("down");
    }
    key("spc");
  }
  void OpenDocWidget(unsigned row);
  void SaveDocWidget(const char *name, std::string_view markup, unsigned cursor_count = 0);
  void CompleteDocWidget(const char *name, std::string_view field, std::string_view markup,
                         unsigned cursor_count = 0);
  void RunDocWidgetContent();
  void RunDocWidgetControls();
  void RunSpriteResourceActions();
  void RunDocRunKey();
  void RunFileManager();
  void RunDocGraphics();
  void RunDocMouseRelease();
  void RunDocPendingRelease();
  void RunControlCaptureOrigin();
  void RunKeyboardMenuPointer();
  void RunKeyboardMenuFocus();
  void RunMouseMenuFocus();
  void RunDocHighlight();
  void RunDocClipboard();
  void RunRevFile();
  void RunDocMacro();
  void RunDocFind();
  void RunFindWizard();
  void RunDocRenumAsm();
  void RunFileDiff();
  void RunDocUndo();
  void RunDocBorderLabels();
  void RunDocBorderTitle();
  void RunTerminalFileMenu();
  void RunScreenCastVideo();
  void GodForms(const std::array<uint64_t,3> &mouse,std::string_view probe);
  void RunPrograms();
  void RunSpriteDrawing();
  void RunSpriteBitMap();
  void RunSpriteMesh(bool multicore);
  void RunGames();
};

inline void DriveCharacterGraphics(
    CMonitor &vm, const fs::path &dir, const std::string &boot, bool reference,
    bool tic = false, bool breaks = false, bool screen_capture = false,
    bool spline = false, bool flood_fill = false, bool blot = false,
    bool sprite_flood = false, bool music_demo = false,
    std::span<const CTextProbe> text_probes = {},
    std::span<const CModuleFile> module_files = {},
    uint64_t memory_limit = 0x20000000,
    std::string_view startup_output = {},
    CStockStartup stock = CStockStartup::None,
    CDesktopTest desktop = CDesktopTest::None)
{
  CCharacterGraphicsTest test{vm, dir, boot, reference, tic, breaks, screen_capture,
      spline, flood_fill, blot, sprite_flood, music_demo, text_probes, module_files,
      memory_limit, startup_output, stock, desktop};
  test.RunDesktop();
}
