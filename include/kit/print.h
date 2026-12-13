#ifndef KIT_PRINT_H
#define KIT_PRINT_H

#ifdef __cplusplus
extern "C" {
#endif

void kit_putchar_fd(char c, int fd);
void kit_putstr_fd(char *s, int fd);
void kit_putendl_fd(char *s, int fd);
void kit_putnbr_fd(int n, int fd);

#ifdef __cplusplus
}
#endif

#endif
