#include <stdio.h>
#include <sys/resource.h>

int main(void)
{
    struct rlimit rl;

    if (getrlimit(RLIMIT_CORE, &rl) == -1) {
        perror("getrlimit");
        return 1;
    }

    printf("Soft limit: %llu\n",
           (unsigned long long)rl.rlim_cur);

    printf("Hard limit: %llu\n",
           (unsigned long long)rl.rlim_max);

    return 0;
}
