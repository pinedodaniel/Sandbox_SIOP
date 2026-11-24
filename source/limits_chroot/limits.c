#include "limits.h"
#include <errno.h>
#include <grp.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int crea() {
  if (mkdir("/tmp/jaula", 0755) == -1 && errno != EEXIST) {
    perror("mkdir");
    return 1;
  }
  if (mkdir("/tmp/jaula/jocs_prova", 0755) == -1 && errno != EEXIST) {
    perror("mkdir");
    return 1;
  }
  return 0;
}

int crood() {
  const char *nueva_raiz = "/tmp/jaula";

  if (chroot(nueva_raiz) != 0) {
    perror("Error en chroot (¿ejecutaste con sudo?)");
    return 1;
  }
  return 0;
}

int cdir() {
  if (chdir("/") != 0) {
    perror("Error en chdir");
    return 1;
  }
  return 0;
}

int groups() {
  if (setgroups(0, NULL) != 0) {
    perror("Error al limpiar grupos suplementarios");
    return 1;
  }
  return 0;
}

int gid(int gid) {
  if (setgid(gid) != 0) {
    perror("Error en setgid");
    return 1;
  }
  return 0;
}

int uid(int uid) {
  if (setuid(uid) != 0) {
    perror("Error en setuid");
    return 1;
  }
  return 0;
}
