#include <sstream>
#include <iostream>
#include <orbis/libkernel.h>

#include "../../_common/log.h"

std::stringstream debugLogStream;

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    DEBUGLOG << "GMod PS4 project: native homebrew smoke test";
    DEBUGLOG << "Milestone 0: executable launched successfully.";
    DEBUGLOG << "This is NOT Garry's Mod yet.";

    for (;;)
    {
        sceKernelUsleep(1000000);
    }

    return 0;
}
