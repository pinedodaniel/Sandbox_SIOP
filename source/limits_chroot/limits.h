#ifndef LIMITES_H
#define LIMITES_H

#include <unistd.h>

/* Basicamente crea la jaula*/
/* Pre: Cert */
/* Post: Crea el directorio /tmp/jaula y hace chroot(/tmp/jaula) */
static int crood();

/* Encierra al hijo en la jaula */
/* Pre:  Cert */
/* Post: lo encierra y ya no hay mas */
static int cdir();

/*  Configura els grups.
    Pre: Cert
    Post: La llista de grups secundaris del procés queda completament buida.
    Retorna 0 si s'ha executat correctament; false en cas contrari. */
static int groups();

/*  Pre: @gid@ == 65534 (nogroup)
    Post: La llista de grups secundaris del procés queda completament buida.
    Retorna 0 si s'ha executat correctament; false en cas contrari. */
static int gid(int gid);

/*  Pre: @uid@ == 65534 (nobody)
    Post: La llista de grups secundaris del procés queda completament buida.
    Retorna 0 si s'ha executat correctament; false en cas contrari. */
static int uid(int uid);

#endif
