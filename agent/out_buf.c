#include "ms3agent.h"

void out_flush(Out *o) {
    if (o->n > 0) { DWORD w; WriteFile(o->h, o->buf, (DWORD)o->n, &w, NULL); o->n = 0; }
}
void out_add(Out *o, const char *fmt, ...) {
    char tmp[1024];
    va_list ap; va_start(ap, fmt);
    int k = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (k <= 0) return;
    if (k > (int)sizeof(tmp) - 1) k = (int)sizeof(tmp) - 1;
    if (o->n + k > (int)sizeof(o->buf)) out_flush(o);
    memcpy(o->buf + o->n, tmp, (size_t)k); o->n += k;
}

void strip_crlf(char *s) {
    for (; *s; s++) if (*s == '\r' || *s == '\n') *s = ' ';
}

int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
