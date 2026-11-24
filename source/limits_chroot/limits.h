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

static int groups();

static int gid(int gid);

static int uid(int uid);

#endif
