#ifndef FILTER_H
#define FILTER_H

#include <seccomp.h>
#include <unistd.h>

/*  Inicialitzacio. Crea un filtre amb politica blacklist (per defecte ALLOW)
    i guarda la direccio del filtre a ctx.
    Pre: S'ha de cridar dins del proces fill.
    Post: Reserva memoria i inicialitza un context de filtre. Retorna un punter no nul si te exit;
          NULL en cas contrari. */
scmp_filter_ctx crear_filtro();

/*  Configuracio dels filtres. Afegeix regles SCMP_ACT_TRACE per a syscalls
    sensibles (proces, fitxers, xarxa, sistema/privilegis) perque ptrace les pugui observar.
    Pre: ctx no nul.
         La syscall execve() ha d'estar inclosa dins de les vigilades.
    Post: S'han registrat a ctx totes les regles de vigilancia.
          Retorna 0 si totes les regles s'han afegit correctament; retorna < 0 en cas d'error. */
int añadir_filtros(scmp_filter_ctx ctx);

/*  Construccio real del filtre.
    Pre: ctx no nul i conte les regles afegides.
         S'ha d'executar dins del proces fill DESPRES de fer chroot(), baixar privilegis
         (groups, gid, uid) i activar ptrace(PTRACE_TRACEME), i JUST ABANS d'execve().
    Post: El filtre s'introdueix al Kernel d'una forma IRREVERSIBLE.
          Allibera la memoria d'espai d'usuari de ctx, retorna 0 si te exit; retorna < 0 en cas d'error.*/
int cargar_filtro(scmp_filter_ctx ctx);

#endif
