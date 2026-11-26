#include "rules.h"
#include <fcntl.h>
#include <libaudit.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

void llegir_regles(char buf[4096], char peligrosas[100][64], const char *fitxer,
                   int *n) {
  int fd = open(fitxer, O_RDONLY);
  int len = read(fd, buf, 4095);
  close(fd);
  buf[len] = '\0';
  *n = atoi(buf);
  int pos = 0;
  while (buf[pos] != '\n')
    pos++;
  pos++;

  for (int i = 0; i < *n && buf[pos] != '\0'; i++) {
    int j = 0;
    while (buf[pos] != '\n' && buf[pos] != '\0') {
      peligrosas[i][j] = buf[pos];
      j++;
      pos++;
    }
    peligrosas[i][j] = '\0';
    pos++;
  }
}
