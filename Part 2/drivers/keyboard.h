#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

#define KEYBOARD_DATA_PORT 0x60

#define KEY_UP   0x11
#define KEY_DOWN 0x12

#define KEY_F1 0x15
#define KEY_F2 0x16
#define KEY_F3 0x17
#define KEY_F4 0x18
#define KEY_F5 0x19
#define KEY_F6 0x1A
#define KEY_F7 0x1B

typedef const char *(*completion_function)(const char *prefix);

void keyboard_set_completion(completion_function function);
unsigned int keyboard_history_count(void);
const char *keyboard_history_get(unsigned int index);

u8int keyboard_read_scan_code(void);
char keyboard_scan_code_to_ascii(u8int scan_code);

void keyboard_buffer_put(char character);
char keyboard_getc(void);
int keyboard_try_getc(char *character);
char getc(void);
int readline(char *buffer, u32int capacity);

#endif
