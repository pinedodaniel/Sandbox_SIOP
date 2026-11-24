#ifndef LIMITES_H
#define LIMITES_H

#include <unistd.h>

int crea();

/* Basicamente crea la jaula*/
/* Pre: Cert */
/* Post: Crea el directorio /tmp/jaula y hace chroot(/tmp/jaula) */
int crood();

/* Encierra al hijo en la jaula */
/* Pre:  Cert */
/* Post: lo encierra y ya no hay mas */
int cdir();

/*  Configura els grups.
    Pre: Cert
    Post: La llista de grups secundaris del procés queda completament buida.
    Retorna 0 si s'ha executat correctament; false en cas contrari. */
int groups();

/*  Pre: @gid@ == 65534 (nogroup)
    Post: La llista de grups secundaris del procés queda completament buida.
    Retorna 0 si s'ha executat correctament; false en cas contrari. */
int gid(int gid);

/*  Pre: @uid@ == 65534 (nobody)
    Post: El usuario implicito se cambia a nobody y se queda sin permisos.
    Retorna 0 si s'ha executat correctament; false en cas contrari. */
int uid(int uid);

#endif
