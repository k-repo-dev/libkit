#ifndef KIT_ASCII_H
#define KIT_ASCII_H

#ifdef __cplusplus
extern "C" {
#endif

int kit_isalpha(int c);
int kit_isdigit(int c);
int kit_isalnum(int c);
int kit_isascii(int c);
int kit_isprint(int c);
int kit_toupper(int c);
int kit_tolower(int c);

#ifdef __cplusplus
}
#endif

#endif
