#include <fcntl.h>
#include <libaudit.h>
#include <limits.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  while (1) {
    fork();
  }
  return 0;
}
