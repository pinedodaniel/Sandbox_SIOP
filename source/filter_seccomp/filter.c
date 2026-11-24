#include "filter.h"
#include <seccomp.h>
#include <stdio.h>

scmp_filter_ctx crear_filtro()
{
  /* Blacklist: por defecto se permite todo; solo se vigilan syscalls
     sensibles con ptrace. */
  scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ALLOW);
  return ctx;
}

int añadir_filtros(scmp_filter_ctx ctx)
{
  int codigo = 0;

  /* Syscalls vigiladas por ptrace: proceso, ficheros, red y sistema. */
  int vigiladas[] = {
      /* Ejecución / creación de procesos */
      SCMP_SYS(execve),        SCMP_SYS(execveat),
      SCMP_SYS(fork),          SCMP_SYS(vfork),
      SCMP_SYS(clone),         SCMP_SYS(clone3),
      SCMP_SYS(kill),          SCMP_SYS(tkill),
      SCMP_SYS(tgkill),        SCMP_SYS(ptrace),
      /* Ficheros / directorios / permisos */
      SCMP_SYS(open),          SCMP_SYS(openat),
      SCMP_SYS(openat2),       SCMP_SYS(creat),
      SCMP_SYS(unlink),        SCMP_SYS(unlinkat),
      SCMP_SYS(rename),        SCMP_SYS(renameat),
      SCMP_SYS(renameat2),     SCMP_SYS(mkdir),
      SCMP_SYS(mkdirat),       SCMP_SYS(rmdir),
      SCMP_SYS(chmod),         SCMP_SYS(fchmod),
      SCMP_SYS(fchmodat),      SCMP_SYS(chown),
      SCMP_SYS(fchown),        SCMP_SYS(lchown),
      SCMP_SYS(fchownat),      SCMP_SYS(symlink),
      SCMP_SYS(symlinkat),     SCMP_SYS(link),
      SCMP_SYS(linkat),        SCMP_SYS(truncate),
      SCMP_SYS(ftruncate),
      /* Red */
      SCMP_SYS(socket),        SCMP_SYS(connect),
      SCMP_SYS(bind),          SCMP_SYS(listen),
      SCMP_SYS(accept),        SCMP_SYS(accept4),
      SCMP_SYS(sendto),        SCMP_SYS(recvfrom),
      SCMP_SYS(sendmsg),       SCMP_SYS(recvmsg),
      SCMP_SYS(sendmmsg),      SCMP_SYS(recvmmsg),
      SCMP_SYS(shutdown),      SCMP_SYS(socketpair),
      /* Sistema / privilegios / namespaces */
      SCMP_SYS(mount),         SCMP_SYS(umount2),
      SCMP_SYS(pivot_root),    SCMP_SYS(chroot),
      SCMP_SYS(setuid),        SCMP_SYS(setgid),
      SCMP_SYS(setreuid),      SCMP_SYS(setregid),
      SCMP_SYS(setresuid),     SCMP_SYS(setresgid),
      SCMP_SYS(setgroups),     SCMP_SYS(capset),
      SCMP_SYS(reboot),        SCMP_SYS(sethostname),
      SCMP_SYS(setdomainname), SCMP_SYS(unshare),
      SCMP_SYS(setns),         SCMP_SYS(init_module),
      SCMP_SYS(finit_module),  SCMP_SYS(delete_module),
      SCMP_SYS(iopl),          SCMP_SYS(ioperm),
      SCMP_SYS(kexec_load),    SCMP_SYS(kexec_file_load),
  };

  for (size_t i = 0; i < sizeof(vigiladas) / sizeof(*vigiladas); i++)
  {
    codigo = seccomp_rule_add(ctx, SCMP_ACT_TRACE(vigiladas[i]), vigiladas[i], 0);
    if (codigo < 0)
      return codigo;
  }
  return 0;
}

int cargar_filtro(scmp_filter_ctx ctx)
{
  if (seccomp_load(ctx) < 0)
  {
    fprintf(stderr, "seccomp load falló\n");
    seccomp_release(ctx);
    return -1;
  }
  seccomp_release(ctx);
  return 0;
}
