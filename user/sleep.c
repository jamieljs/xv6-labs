#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc >= 2) {
    pause(atoi(argv[1]));
  } else {
    write(1, "error: please enter number of ticks\n", 36);
  }
}
