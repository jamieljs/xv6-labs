#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

#define DATASIZE (8*4096)

int
main(int argc, char *argv[])
{
  char *buf = sbrk(DATASIZE + PGSIZE);
  char marker[] = "This may help.";
  int marker_space = 16;
  for (int i = 0; i < DATASIZE + PGSIZE - marker_space; i++) {
    if (strcmp(buf + i, marker) == 0) {
      printf("%s\n", buf + i + marker_space);
      break;
    }
  }
}
