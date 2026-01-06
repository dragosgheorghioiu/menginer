#include "os.h"

#ifdef _WIN32
#include "os_windows.c"
#else
#ifdef __APPLE__
#include "os_mac.c"
#else
#ifdef __linux__
#include "os_linux.c"
#endif
#endif
#endif
