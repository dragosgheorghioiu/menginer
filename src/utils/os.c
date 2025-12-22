#include "os.h"

#ifdef _WIN32
#include "os_windows.c"
#else
#include "os_linux.c"
#endif
