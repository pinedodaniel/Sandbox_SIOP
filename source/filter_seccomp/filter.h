#ifndef FILTER_H
#define FILTER_H

#include <seccomp.h>
#include <unistd.h>

/*  Inicializació. Crea un filtre y es guarda la DIRECCIÓ DEL FILTRE en ctx.
    Pre: S'ha de cridar dins del procés fill.
    Post: Reserva memòria i inicialitza un context de filtre. Retorna un punter no nul ctx si té èxit;
          false en cas contrari. */
static scmp_filter_ctx crear_filtro();

/*  Configuració dels filtres. S'afegeix al filtre ctx un vector @permitidas[i]@ que inclou totes les funcions permitides, i
    un altre vector @vigiladas[i]@ on les funcions són controlades per ptrace.
    Pre: ctx no nul.
         La syscall execve() ha d'estar inclosa dins de @permitidas@.
    Post: S'han registrar a ctx totes les regles.
          Retorna 0 si totes les regles s'han afegit correctament; retorna < 0 en cas d'error. */
static int añadir_filtros(scmp_filter_ctx ctx);

/*  Construcció real del filtre.
    Pre: ctx no nul i conté les regles afegides.
         S'ha d'executar dins del procés fill DESPRÉS de fer chroot(), baixar privilegis
         (groups, gid, uid) i activar ptrace(PTRACE_TRACEME), i JUST ABANS d'execve().
    Post: El filtre s'introdueix al Kernel d'una forma IRREVERSIBLE.
          Alliebra la memòria d'espai d'usuari de ctx, retorna 0 si té èxit; retorna < 0 en cas d'error.*/
static int cargar_filtro(scmp_filter_ctx ctx);

#endif
