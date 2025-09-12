#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

char*
fmtname(char *path)
{
  char *p;

  // Find first character after last slash.
  for(p=path+strlen(path); p >= path && *p != '/'; p--)
    ;
  p++;
  return p;
}

void
run_exec(char *path, int exec_argc, char *exec_argv[])
{
  char *argv[MAXARG];
  for (int i = 0; i < exec_argc; i++) {
    argv[i] = exec_argv[i];
  }
  argv[exec_argc] = path;
  argv[exec_argc+1] = 0;

  if (fork() == 0) {
    exec(argv[0], argv);
  } else {
    wait(0);
  }
}

void
find(char *path, char *name, int exec_argc, char *exec_argv[])
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if((fd = open(path, O_RDONLY)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  switch(st.type){
    case T_FILE:
      if (strcmp(fmtname(path), name) == 0) {
        if (exec_argc == -1) {
          printf("%s\n", path);
        } else {
          run_exec(path, exec_argc, exec_argv);
        }
      }
      break;

  case T_DIR:
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
      printf("find: path too long\n");
      break;
    }
    strcpy(buf, path);
    p = buf+strlen(buf);
    *p++ = '/';
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inum == 0 || strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
        continue;
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;
      find(buf, name, exec_argc, exec_argv);
    }
    break;
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  if(argc < 3){
    exit(1);
  }
  
  // check if "-exec" appears
  int execpos = -1;
  for (int i = 1; i < argc; i++) {
    if(strcmp(argv[i], "-exec") == 0) {
      execpos = i;
      break;
    }
  }

  if(execpos == -1) {
    char *filename = argv[argc-1];
    for (int i = 1; i < argc-1; i++) {
      find(argv[i], filename, -1, 0);
    }
  } else {
    char *filename = argv[execpos-1];
    int exec_argc = argc - execpos - 1;
    char **exec_argv = &argv[execpos+1];

    for (int i = 1; i < execpos-1; i++) {
      find(argv[i], filename, exec_argc, exec_argv);
    }
  }
  exit(0);
}
