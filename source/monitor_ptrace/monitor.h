#ifndef MONITOR_H
#define MONITOR_H

#include <libaudit.h>
/* Regs es un puntero a la estructura que tiene una foto de todos los registros
  de la cpu en el momento en else { que se detuvo. I maquina devuelve la
  arquitectura del processador*/

static void imprimir_syscall(const struct user_regs_struct *regs, int maquina);

#endif
