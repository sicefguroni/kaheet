#ifndef KAHEET_QUESTION_BANK_H
#define KAHEET_QUESTION_BANK_H

#include <stdbool.h>
#include <stddef.h>

/* CSV question bank loader. Format: docs/ARCHITECTURE.md §7. */

#define BANK_MAX_QUESTIONS 100
#define BANK_QUESTION_MAX  200
#define BANK_CHOICE_MAX     60
#define BANK_TITLE_MAX      63
#define BANK_TIME_MIN_S      5
#define BANK_TIME_MAX_S     60

typedef struct Question {
    char text[BANK_QUESTION_MAX + 1];
    char choices[4][BANK_CHOICE_MAX + 1];
    int  correct;        /* 1-4 */
    int  time_limit_s;
} Question;

/* About 45 KB: allocate with malloc, not on a thread's stack. */
typedef struct QuestionBank {
    char     title[BANK_TITLE_MAX + 1];   /* from "# title:", else the file name */
    Question questions[BANK_MAX_QUESTIONS];
    int      count;
} QuestionBank;

/* Both return false and write "file:line: reason" into err on failure. */
bool bank_parse(const char *text, const char *filename,
                QuestionBank *out, char *err, size_t err_len);
bool bank_load(const char *path, QuestionBank *out, char *err, size_t err_len);

#endif
