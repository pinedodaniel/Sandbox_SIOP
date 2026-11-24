#ifndef FILTER_H
#define FILTER_H

#include <seccomp.h>
#include <unistd.h>

static scmp_filter_ctx crear_filtro();

static int añadir_filtros(scmp_filter_ctx ctx);

static int cargar_filtro(scmp_filter_ctx ctx);

#endif
