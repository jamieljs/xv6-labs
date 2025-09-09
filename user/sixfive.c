#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void check_and_print(int num_len, char number[]) {
  if (num_len == 0 || num_len >= 20) {
    return;
  }
  number[num_len] = '\0';
  int n = atoi(number);
  if (n % 5 == 0 || n % 6 == 0) {
    if (n == 0) {
      write(1, "0\n", 2);
    } else {
      int start = 0;
      while (number[start] == '0') {
        start++;
      }
      char trimmed[20];
      for (int i = start; i <= num_len; i++) {
        trimmed[i-start] = number[i];
      }
      write(1, trimmed, strlen(trimmed));
      write(1, "\n", 1);
    }
  }
}

int
main(int argc, char *argv[])
{
  if (argc >= 2) {
    char seps[] = "-\r\t\n./,";
 
    for(int i = 1; i < argc; i++){
      int fd = open(argv[i], 0);
      if (fd < 0) {
        write(1, "error: cannot read file ", 24);
        write(1, argv[i], strlen(argv[i]));
        write(1, "\n", 1);
        exit(1);
      }

      char buf[1];
      char number[20];
      int num_len = 0;

      while (read(fd, buf, 1) == 1) {
        if (buf[0] >= '0' && buf[0] <= '9' && num_len < 20) {
          number[num_len++] = buf[0];
        } else if (strchr(seps, buf[0])) {
          check_and_print(num_len, number);
          num_len = 0;
        }
      }

      if (num_len > 0) {
        check_and_print(num_len, number);
      }
    }
  } else {
    write(1, "error: please specify filename\n", 36);
  }
}
