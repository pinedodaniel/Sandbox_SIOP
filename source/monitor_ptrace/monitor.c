#include <libaudit.h>
#include <stdio.h>
#include <sys/user.h>

static void imprimir_syscall(const struct user_regs_struct *regs, int maquina) {
  const char *nombre = audit_syscall_to_name((int)regs->orig_rax, maquina);
  printf("Syscall: %s (%llu) | args: 0x%llx, 0x%llx, 0x%llx\n",
         nombre ? nombre : "desconocida", regs->orig_rax, regs->rdi, regs->rsi,
         regs->rdx);
}
