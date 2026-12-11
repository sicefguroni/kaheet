#include "check.h"
#include "question_bank.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEADER "question,choice1,choice2,choice3,choice4,correct,time_limit\n"

static QuestionBank *bank;
static char err[256];

static bool parse(const char *text) {
    memset(bank, 0, sizeof(*bank));
    err[0] = '\0';
    return bank_parse(text, "bank.csv", bank, err, sizeof(err));
}

/* line_tag is e.g. ":3:" */
static bool fails_on_line(const char *text, const char *line_tag) {
    return !parse(text) && strstr(err, line_tag) != NULL;
}

static int test_valid(void) {
    int f = 0;

    CHECK(f, parse("# title: Demo Bank\n" HEADER
                   "What is 1+1?,1,2,3,4,2,15\n"));
    CHECK(f, strcmp(bank->title, "Demo Bank") == 0);
    CHECK(f, bank->count == 1);
    CHECK(f, strcmp(bank->questions[0].text, "What is 1+1?") == 0);
    CHECK(f, strcmp(bank->questions[0].choices[3], "4") == 0);
    CHECK(f, bank->questions[0].correct == 2);
    CHECK(f, bank->questions[0].time_limit_s == 15);

    /* No title line: the title falls back to the file name. */
    CHECK(f, parse(HEADER "Q?,a,b,c,d,1,10\n"));
    CHECK(f, strcmp(bank->title, "bank.csv") == 0);

    /* UTF-8 BOM (added by Excel) is skipped, so the title is still read. */
    CHECK(f, parse("\xEF\xBB\xBF# title: BOM Bank\n" HEADER "Q?,a,b,c,d,1,10\n"));
    CHECK(f, strcmp(bank->title, "BOM Bank") == 0);
    CHECK(f, parse("\xEF\xBB\xBF" HEADER "Q?,a,b,c,d,1,10\n"));
    CHECK(f, bank->count == 1);

    /* The title must be on line 1: after a blank line it is not a title. */
    CHECK(f, fails_on_line("\n# title: Late\n" HEADER "Q?,a,b,c,d,1,10\n", ":2:"));

    /* Windows line endings and a trailing blank line. */
    CHECK(f, parse("question,choice1,choice2,choice3,choice4,correct,time_limit\r\n"
                   "Q1?,a,b,c,d,1,10\r\nQ2?,a,b,c,d,4,60\r\n\r\n"));
    CHECK(f, bank->count == 2);
    CHECK(f, strcmp(bank->questions[1].choices[0], "a") == 0);
    CHECK(f, bank->questions[1].time_limit_s == 60);

    /* Last line without a newline at the end. */
    CHECK(f, parse(HEADER "Q?,a,b,c,d,3,5"));
    CHECK(f, bank->count == 1 && bank->questions[0].correct == 3);

    return f;
}

static int test_quotes(void) {
    int f = 0;

    /* A comma inside quotes is part of the text. */
    CHECK(f, parse(HEADER "\"Hello, world?\",a,\"b, c\",d,e,1,10\n"));
    CHECK(f, strcmp(bank->questions[0].text, "Hello, world?") == 0);
    CHECK(f, strcmp(bank->questions[0].choices[1], "b, c") == 0);

    /* "" inside quotes is one literal quote character. */
    CHECK(f, parse(HEADER "\"Who sang \"\"Hello\"\"?\",a,b,c,d,1,10\n"));
    CHECK(f, strcmp(bank->questions[0].text, "Who sang \"Hello\"?") == 0);

    /* A quote that is never closed. */
    CHECK(f, fails_on_line(HEADER "\"Unclosed,a,b,c,d,1,10\n", ":2:"));

    /* Text after a closing quote. */
    CHECK(f, fails_on_line(HEADER "\"abc\"x,a,b,c,d,1,10\n", ":2:"));
    CHECK(f, strstr(err, "after a closing quote") != NULL);
    CHECK(f, fails_on_line(HEADER "Q?,\"a\" ,b,c,d,1,10\n", ":2:"));

    /* A quote inside an unquoted field is kept as a literal character. */
    CHECK(f, parse(HEADER "5\" floppy?,a,b\"c,c,d,1,10\n"));
    CHECK(f, strcmp(bank->questions[0].text, "5\" floppy?") == 0);
    CHECK(f, strcmp(bank->questions[0].choices[1], "b\"c") == 0);

    return f;
}

static int test_errors(void) {
    int f = 0;

    /* Missing or wrong header row. */
    CHECK(f, fails_on_line("Q?,a,b,c,d,1,10\n", ":1:"));
    CHECK(f, fails_on_line("# title: X\nQ?,a,b,c,d,1,10\n", ":2:"));

    /* Wrong number of fields (line 3 = second question row). */
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,1,10\nQ?,a,b,c,1,10\n", ":3:"));
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,e,1,10\n", ":2:"));

    /* correct must be 1-4 and a number. */
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,5,10\n", ":2:"));
    CHECK(f, strstr(err, "correct") != NULL);
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,0,10\n", ":2:"));
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,two,10\n", ":2:"));

    /* time_limit must be 5-60. */
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,1,4\n", ":2:"));
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,1,61\n", ":2:"));
    CHECK(f, fails_on_line(HEADER "Q?,a,b,c,d,1,\n", ":2:"));

    /* '|' would break the protocol. */
    CHECK(f, fails_on_line(HEADER "A|B?,a,b,c,d,1,10\n", ":2:"));
    CHECK(f, fails_on_line(HEADER "Q?,a,b|x,c,d,1,10\n", ":2:"));

    /* Empty question or choice. */
    CHECK(f, fails_on_line(HEADER ",a,b,c,d,1,10\n", ":2:"));
    CHECK(f, strstr(err, "question is empty") != NULL);
    CHECK(f, fails_on_line(HEADER "Q?,a,,c,d,1,10\n", ":2:"));
    CHECK(f, strstr(err, "choice is empty") != NULL);
    CHECK(f, fails_on_line(HEADER "\"\",a,b,c,d,1,10\n", ":2:"));

    /* Empty bank. */
    CHECK(f, !parse(HEADER));
    CHECK(f, !parse(""));

    return f;
}

static int test_limits(void) {
    int f = 0;
    char *text = malloc(40000);
    char *p;
    int i;

    if (text == NULL) {
        return 1;
    }

    /* Question of exactly 200 chars is OK, 201 is not. */
    p = text + sprintf(text, HEADER);
    memset(p, 'q', 200);
    strcpy(p + 200, ",a,b,c,d,1,10\n");
    CHECK(f, parse(text));
    CHECK(f, strlen(bank->questions[0].text) == 200);

    p = text + sprintf(text, HEADER);
    memset(p, 'q', 201);
    strcpy(p + 201, ",a,b,c,d,1,10\n");
    CHECK(f, fails_on_line(text, ":2:"));

    /* Choice of exactly 60 chars is OK. */
    p = text + sprintf(text, HEADER "Q?,");
    memset(p, 'c', 60);
    strcpy(p + 60, ",b,c,d,1,10\n");
    CHECK(f, parse(text));
    CHECK(f, strlen(bank->questions[0].choices[0]) == 60);

    /* Choice of 61 chars is too long. */
    p = text + sprintf(text, HEADER "Q?,");
    memset(p, 'c', 61);
    strcpy(p + 61, ",b,c,d,1,10\n");
    CHECK(f, fails_on_line(text, ":2:"));

    /* 100 questions is OK; the 101st (line 102) is too many. */
    p = text + sprintf(text, HEADER);
    for (i = 0; i < 100; i++) {
        p += sprintf(p, "Q%d?,a,b,c,d,1,10\n", i);
    }
    CHECK(f, parse(text));
    CHECK(f, bank->count == 100);
    sprintf(p, "Q100?,a,b,c,d,1,10\n");
    CHECK(f, fails_on_line(text, ":102:"));

    /* Title of exactly 63 chars is OK, 64 is too long. */
    p = text + sprintf(text, "# title: ");
    memset(p, 't', 63);
    sprintf(p + 63, "\n" HEADER "Q?,a,b,c,d,1,10\n");
    CHECK(f, parse(text));
    CHECK(f, strlen(bank->title) == 63);

    p = text + sprintf(text, "# title: ");
    memset(p, 't', 64);
    sprintf(p + 64, "\n" HEADER "Q?,a,b,c,d,1,10\n");
    CHECK(f, fails_on_line(text, ":1:"));
    CHECK(f, strstr(err, "title is longer") != NULL);

    /* A line of 2048+ chars is rejected, not cut off. */
    p = text + sprintf(text, HEADER);
    memset(p, 'q', 3000);
    strcpy(p + 3000, ",a,b,c,d,1,10\n");
    CHECK(f, fails_on_line(text, ":2:"));
    CHECK(f, strstr(err, "line is too long") != NULL);

    free(text);
    return f;
}

static int test_real_files(void) {
    int f = 0;

    CHECK(f, bank_load(KAHEET_DATA_DIR "/networking.csv", bank, err, sizeof(err)));
    CHECK(f, strcmp(bank->title, "CMSC 137 Networking Trivia") == 0);
    CHECK(f, bank->count == 12);
    if (f != 0) {
        fprintf(stderr, "  networking.csv: %s\n", err);
    }

    CHECK(f, bank_load(KAHEET_DATA_DIR "/random.csv", bank, err, sizeof(err)));
    CHECK(f, strcmp(bank->title, "Random Trivia") == 0);
    CHECK(f, bank->count == 15);
    /* Quoted field with a comma. */
    CHECK(f, strcmp(bank->questions[0].text,
                    "How many cards are in a standard deck, not counting jokers?") == 0);

    CHECK(f, bank_load(KAHEET_DATA_DIR "/popculture.csv", bank, err, sizeof(err)));
    CHECK(f, strcmp(bank->title, "Pop Culture") == 0);
    CHECK(f, bank->count == 15);
    /* "" escaped quotes. */
    CHECK(f, strcmp(bank->questions[4].text,
                    "Who first wrote and recorded \"I Will Always Love You\"?") == 0);
    if (f != 0) {
        fprintf(stderr, "  last error: %s\n", err);
    }

    CHECK(f, !bank_load(KAHEET_DATA_DIR "/does-not-exist.csv", bank, err, sizeof(err)));

    return f;
}

int test_csv(void) {
    int f = 0;

    bank = malloc(sizeof(*bank));
    if (bank == NULL) {
        fprintf(stderr, "FAIL test_csv: out of memory\n");
        return 1;
    }

    f += test_valid();
    f += test_quotes();
    f += test_errors();
    f += test_limits();
    f += test_real_files();

    free(bank);
    return f;
}
