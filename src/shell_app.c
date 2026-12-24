#if !defined(__AVR_ATmega16__)
#include "../shell/shell.c"

#include "ramdisk.h"

AUTO_REGISTER_APP(ARCHIVE_ID_SHELL, shell_main, 192);
#endif
