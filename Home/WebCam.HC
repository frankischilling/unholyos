// Keep the original terminal free while a bordered window owns the camera.
"Click the iSight window and press a key to stop.\n";
User("WinBorder(ON);WinHorz(38,77);WinVert(9,38);"
     "Fs->title_src=TTS_CONST;StrCpy(Fs->task_title,\"iSight\");"
     "if (ISightPreview) Exit;\n");
