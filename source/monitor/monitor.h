

int error_en_x ()

void leer_cadena(pid_t pid, unsigned long addr, char *buf, size_t max) {
    size_t i = 0;
    while (i + 8 < max) {
        errno = 0;
        long w = ptrace(PTRACE_PEEKDATA, pid, addr + i, 0);
        if (errno) break;
        memcpy(buf + i, &w, 8);
        if (memchr(&w, 0, 8)) break;   // fin de cadena
        i += 8;
    }
    buf[max - 1] = '\0';
}
