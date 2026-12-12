// testing error_handling.c
// gcc -Wall -Wextra -std=c99 -o test_error_handling test_error_handling.c error_handling.c
#include <stdio.h>
#include "error_handling.h"

int passed = 0, failed = 0;

void check(int ok, const char *name)
{
    if (ok) { passed++; printf("PASS  %s\n", name); }
    else    { failed++; printf("FAIL  %s\n", name); }
}

int main(void)
{
    int choice;

    check(is_blank_query("") == 1, "empty query is blank");
    check(is_blank_query("    ") == 1, "only spaces is blank");
    check(is_blank_query("!!! ---") == 1, "only punctuation is blank");
    check(is_blank_query("  energy  ") == 0, "energy is not blank");
    check(is_txt_file("doc1.txt") == 1, "doc1.txt is a txt file");
    check(is_txt_file("notes.md") == 0, "notes.md is not");
    check(is_txt_file("txt") == 0, "no dot is not");
    check(is_txt_file("a.txt.bak") == 0, "a.txt.bak is not");
    printf("%d passed, %d failed\n\n", passed, failed);

    // try typing wrong things here e.g. abc, 99, -1
    while (read_int("menu choice (1-7): ", 1, 7, &choice)) {
        printf("ok, you chose %d\n", choice);
        if (choice == 7)
            break;
    }
    printf("bye\n");
    return failed;
}
