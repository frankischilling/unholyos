// Toggle the EFI desktop just like Ctrl-Alt-W.
if (keydev.fp_ctrl_alt_cbs['W'-'A'] &&
    keydev.ctrl_alt_no_shift_descs['W'-'A'] &&
    !StrCmp(keydev.ctrl_alt_no_shift_descs['W'-'A'],"Cmd /Stretch EFI display"))
  (*keydev.fp_ctrl_alt_cbs['W'-'A'])(0);
else
  "EFI stretch unavailable.\n";
