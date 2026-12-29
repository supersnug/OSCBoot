#if defined(__arm__)
#include "ff.h"

extern "C" DWORD get_fattime() {
    return 0; // Leave FAT timestamps unset until a clock has been synchronized.
}
#endif
