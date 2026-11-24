#include "filter.h"
#include <cstdio>
#include <seccomp.h>

static scmp_filter_ctx crear_filtro() {
  scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_KILL_PROCESS);
  return ctx;
}

static int añadir_filtros(scmp_filter_ctx ctx) {
  int codigo = 0;
  int permitidas[] = {SCMP_SYS(read), SCMP_SYS(write),     SCMP_SYS(brk),
                      SCMP_SYS(mmap), SCMP_SYS(munmap),    SCMP_SYS(fstat),
                      SCMP_SYS(exit), SCMP_SYS(exit_group)};

  int vigiladas[] = {SCMP_SYS(execve), SCMP_SYS(openat), SCMP_SYS(connect),
                     SCMP_SYS(clone),  SCMP_SYS(fork),   SCMP_SYS(unlink),
                     SCMP_SYS(socket)};

  for (size_t i = 0; i < sizeof(permitidas) / sizeof(*permitidas); i++) {
    codigo = seccomp_rule_add(ctx, SCMP_ACT_ALLOW, permitidas[i], 0);
  }

  for (size_t i = 0; i < sizeof(vigiladas) / sizeof(*vigiladas); i++) {
    codigo =
        seccomp_rule_add(ctx, SCMP_ACT_TRACE(vigiladas[i]), vigiladas[i], 0);
  }
  return codigo;
}

static int cargar_filtro(scmp_filter_ctx ctx) {
  if (seccomp_load(ctx) < 0) {
    fprint(stderr, "seccomp load falló\n");
    seccomp_release(ctx);
    return -1;
  }
  seccomp_release(ctx);
  return 0;
}
