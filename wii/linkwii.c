#include <sys/select.h>
/* libogc exposes the socket readiness call under its net_ prefix. */
extern int net_select(int,fd_set*,fd_set*,fd_set*,struct timeval*);
#define select net_select
#include "../3ds/s1/link.c"
