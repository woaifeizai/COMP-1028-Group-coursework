#ifndef ERROR_HANDLING_H
#define ERROR_HANDLING_H

/* functions for checking input, can also be used for the menu */

int read_line(char *buf, int size);
int read_int(const char *prompt, int min, int max, int *out);
int is_blank_query(const char *s);
int is_txt_file(const char *path);
void print_error(const char *msg, const char *detail);

#endif
