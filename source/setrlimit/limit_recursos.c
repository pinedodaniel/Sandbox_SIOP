#include "limits.h"
#include <stdio.h>
#include <sys/resource.h>

// Funcion auxiliar para establecer un limite
static int fijar_limite(int recurso,
                        rlim_t soft,
                        rlim_t hard)
{
    struct rlimit rl = {
        .rlim_cur = soft,
        .rlim_max = hard
    };

    if (setrlimit(recurso, &rl) == -1) {
        perror("Error en setrlimit");
        return -1;
    }

    return 0;
}

// Aplica todos los limites de la sandbox
int aplicar_limites(void)
{
    // CPU: 2 segundos soft, 3 hard
    if (fijar_limite(RLIMIT_CPU, 2, 3) == -1)
        return -1;

    // Memoria virtual: 256 MiB
    if (fijar_limite(RLIMIT_AS,
                     256ULL * 1024 * 1024,
                     256ULL * 1024 * 1024) == -1)
        return -1;

    // Maximo 64 descriptores abiertos
    if (fijar_limite(RLIMIT_NOFILE, 64, 64) == -1)
        return -1;

    // Tamano maximo de archivo: 1 MiB
    if (fijar_limite(RLIMIT_FSIZE,
                     1024ULL * 1024,
                     1024ULL * 1024) == -1)
        return -1;

    // Desactivar core dumps
    if (fijar_limite(RLIMIT_CORE, 0, 0) == -1)
        return -1;

    return 0;
}
