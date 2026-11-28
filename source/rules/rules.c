#include "rules.h"
#include <fcntl.h>
#include <libaudit.h>
#include <limits.h>
#include <stdio.h>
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

void event_handler(unsigned int *event, int *sig, pid_t *wpid) {
  if (*event == 0) { // parada por señal normal, no es un evento de ptrace
    if (*sig == SIGXCPU) {
      printf("Sospechoso: ha superado el limite de CPU de la jaula\n");
      kill(*wpid, SIGKILL);
      exit(0);
    }
    if (*sig == SIGXFSZ) {
      printf("Sospechoso: ha superado el limite de tamaño de fichero de la "
             "jaula\n");
      kill(*wpid, SIGKILL);
      exit(0);
    }
    if (*sig == SIGKILL) {
      printf("Sospechoso: El programa ha terminado de manera repentina, "
             "posiblemente ha superado un limite.\n");
      kill(*wpid, SIGKILL);
      exit(0);
    }
  }
}
