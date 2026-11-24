#include "limits.h"

static int crood() {
  const char *nueva_raiz = "/tmp/jaula";
  uid_t uid_limitado = 65534;
  gid_t gid_limitado = 65534;
  if (chroot(nueva_raiz) != 0) {
    perror("Error en chroot (¿ejecutaste con sudo?)");
    return 1;
  }
  return 0;
}

static void cdir();

static void groups();

static void gid();

static int uid() {
    
}
