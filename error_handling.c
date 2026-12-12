#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "error_handling.h"

// print error message, detail can be NULL
void print_error(const char *msg, const char *detail)
{
    if (detail != NULL)
        fprintf(stderr, "[error] %s: %s\n", msg, detail);
    else
        fprintf(stderr, "[error] %s\n", msg);
}

// read one line from the keyboard and remove the '\n'
// return 1 if ok, 0 if there is no more input (ctrl-d)
int read_line(char *buf, int size)
{
    int c;

    if (fgets(buf, size, stdin) == NULL)
        return 0;
    char *nl = strchr(buf, '\n');
    if (nl != NULL)
        *nl = '\0';
    else
        while ((c = getchar()) != '\n' && c != EOF)   // line too long, clear the rest
            ;
    return 1;
}

/* ask again and again until a number between min and max is typed
   return 1 if ok, 0 if no more input */
int read_int(const char *prompt, int min, int max, int *out)
{
    char line[32];
    char *end;
    long value;

    while (1) {
        printf("%s", prompt);
        if (read_line(line, sizeof(line)) == 0)
            return 0;

        value = strtol(line, &end, 10);
        if (end == line || *end != '\0') {   // nothing read, or letters after the number
            print_error("please enter a number", line);
            continue;
        }
        if (value < min || value > max) {
            print_error("number out of range", line);
            continue;
        }
        *out = (int)value;
        return 1;
    }
}

// return 1 if s has no letters (empty, spaces, !!! etc)
int is_blank_query(const char *s)
{
    int i;

    if (s == NULL)
        return 1;
    for (i = 0; s[i] != '\0'; i++)
        if (isalpha((unsigned char)s[i]))
            return 0;
    return 1;
}

// check the file name ends with .txt
int is_txt_file(const char *path)
{
    const char *dot;

    if (path == NULL)
        return 0;
    dot = strrchr(path, '.');
    return dot != NULL && strcmp(dot, ".txt") == 0;
}
