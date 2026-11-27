#ifndef RULES_H
#define RULES_H

#include <sys/types.h>

void llegir_regles(char buf[4096], char peligrosas[100][64], const char *fitxer,
                   int *n);

void event_handler(unsigned int *event, int *sig, pid_t *wpid);

#endif
