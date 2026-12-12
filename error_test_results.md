# Error handling tests

## Before testing (only once)

    cd ~/Documents/Coding/1028coursework/COMP-1028-Group-coursework
    gcc -Wall -Wextra -std=c99 -o index_mini index_mini.c error_handling.c
    gcc -Wall -Wextra -std=c99 -o test_error_handling test_error_handling.c error_handling.c
    touch empty.txt
    echo "!!! ... 123" > nowords.txt
    echo "hello" > notes.md

## Tests 1-6: file errors

Run each command. When it shows `word to search`, press enter to quit.

| No. | Command | Expected | Actual | Pass? |
|-----|---------|----------|--------|-------|
| 1 | `./index_mini doc0.txt abc.txt` | `[error] cannot open file ... abc.txt`, and `doc 0 (doc0.txt): 13 words` | | |
| 2 | `./index_mini doc0.txt empty.txt` | `[warning] empty.txt is empty or has no words` | | |
| 3 | `./index_mini doc0.txt nowords.txt` | `[warning] nowords.txt is empty or has no words` | | |
| 4 | `./index_mini doc0.txt notes.md` | `[error] not a .txt file, skipped: notes.md` | | |
| 5 | `./index_mini abc.txt empty.txt` | `[error] no documents could be loaded`, program ends | | |
| 6 | `./index_mini` | `usage: ./index_mini file1.txt [file2.txt ...]` | | |

## Tests 7-9: search

Run `./index_mini doc0.txt doc1.txt`, then type these after `word to search`. Press enter to quit at the end.

| No. | Type | Expected | Actual | Pass? |
|-----|------|----------|--------|-------|
| 7 | a few spaces, then `!!!` | both times `[error] please type a word` | | |
| 8 | `Energy!!` | `"energy":` doc 0: 1 time(s), doc 1: 3 time(s) | | |
| 9 | `quantumbanana` | `"quantumbanana": not found` | | |

## Tests 10-11: menu input

Run `./test_error_handling`. It prints 8 lines of `PASS` first, then `menu choice (1-7):`.

| No. | Type | Expected | Actual | Pass? |
|-----|------|----------|--------|-------|
| 10a | `abc` | `[error] please enter a number: abc` | | |
| 10b | just press enter | `[error] please enter a number:` | | |
| 10c | `99` | `[error] number out of range: 99` | | |
| 10d | `-1` | `[error] number out of range: -1` | | |
| 10e | `3abc` | `[error] please enter a number: 3abc` | | |
| 11a | `2` (no spaces) | `ok, you chose 2` | | |
| 11b | `7` | `ok, you chose 7`, then `bye` | | |

## Test 12: memory leak

| No. | Command | Expected | Actual | Pass? |
|-----|---------|----------|--------|-------|
| 12 | `leaks --atExit -- ./index_mini doc0.txt doc1.txt`, press enter at `word to search` | `0 leaks for 0 total leaked bytes` | | |

## After testing

    rm empty.txt nowords.txt notes.md

Note: search only uses the first word, e.g. `solar power` only searches `solar`.
