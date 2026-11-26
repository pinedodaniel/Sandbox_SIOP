#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>

int main(void) {
  size_t mida = 16ULL * 1024 * 1024; /* 16 MiB por vuelta */
  size_t total = 0;

  while (1) {
    char *p = malloc(mida);
    if (p == NULL) {
      perror("malloc");
      return 2; /* error: el padre lo puede detectar */
    }
    for (size_t i = 0; i < mida; i++) /* datos variados: ocupa RAM de verdad */
      p[i] = rand();
    total += mida;
    printf("%zu MiB\n", total / (1024 * 1024));
    fflush(stdout);
  }
  return 0;
}
