#include "question_bank.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BANK_FIELDS     7
#define BANK_LINE_CAP   2048
#define BANK_FIELD_CAP  512
#define BANK_FILE_CAP   (1024 * 1024)

static const char BANK_HEADER[] =
    "question,choice1,choice2,choice3,choice4,correct,time_limit";
static const char TITLE_PREFIX[] = "# title:";
static const char UTF8_BOM[] = "\xEF\xBB\xBF";

typedef char Fields[BANK_FIELDS][BANK_FIELD_CAP];

/* Always returns false, so callers can `return bank_fail(...)`. */
static bool bank_fail(char *err, size_t err_len, const char *filename,
                      int line_no, const char *fmt, ...) {
    char reason[160];
    va_list args;

    va_start(args, fmt);
    vsnprintf(reason, sizeof(reason), fmt, args);
    va_end(args);

    if (err != NULL && err_len > 0) {
        snprintf(err, err_len, "%s:%d: %s", filename, line_no, reason);
    }
    return false;
}

/* Returns 1 for a line, 0 at end of text, -1 if the line is too long. Strips "\r". */
static int bank_next_line(const char **cursor, char *buf, size_t cap) {
    const char *start = *cursor;
    const char *end = start;
    size_t len;

    if (*start == '\0') {
        return 0;
    }
    while (*end != '\0' && *end != '\n') {
        end++;
    }
    *cursor = (*end == '\n') ? end + 1 : end;

    len = (size_t)(end - start);
    if (len > 0 && start[len - 1] == '\r') {
        len--;
    }
    if (len >= cap) {
        return -1;
    }
    memcpy(buf, start, len);
    buf[len] = '\0';
    return 1;
}

/* Returns the field count, or -1 with *why set. Handles "quoted, fields" and "". */
static int bank_split(const char *line, Fields fields, const char **why) {
    int count = 0;
    size_t len = 0;
    bool quoted = false;
    const char *c = line;

    if (*c == '"') {
        quoted = true;
        c++;
    }
    for (;; c++) {
        if (quoted && *c == '"' && c[1] == '"') {
            c++;                         /* "" -> " */
        } else if (quoted && *c == '"') {
            quoted = false;
            if (c[1] != ',' && c[1] != '\0') {
                *why = "unexpected text after a closing quote";
                return -1;
            }
            continue;
        } else if (quoted && *c == '\0') {
            *why = "quote is never closed";
            return -1;
        } else if (!quoted && (*c == ',' || *c == '\0')) {
            fields[count++][len] = '\0';
            if (*c == '\0') {
                return count;
            }
            if (count == BANK_FIELDS) {
                *why = "expected 7 fields, found more";
                return -1;
            }
            len = 0;
            if (c[1] == '"') {
                quoted = true;
                c++;
            }
            continue;
        }
        if (len + 1 >= BANK_FIELD_CAP) {
            *why = "field is too long";
            return -1;
        }
        fields[count][len++] = *c;
    }
}

/* Rejects "", "2x" and " 3". */
static bool bank_parse_int(const char *s, int min, int max, int *out) {
    char *end;
    long value;

    if (*s < '0' || *s > '9') {
        return false;
    }
    value = strtol(s, &end, 10);
    if (*end != '\0' || value < min || value > max) {
        return false;
    }
    *out = (int)value;
    return true;
}

/* Returns NULL if valid (and fills q), else the reason. */
static const char *bank_check_row(Fields fields, Question *q) {
    int i;

    for (i = 0; i < BANK_FIELDS; i++) {
        if (strchr(fields[i], '|') != NULL) {
            return "'|' is not allowed (it breaks the protocol)";
        }
    }
    if (fields[0][0] == '\0') {
        return "question is empty";
    }
    if (strlen(fields[0]) > BANK_QUESTION_MAX) {
        return "question is longer than 200 characters";
    }
    for (i = 1; i <= 4; i++) {
        if (fields[i][0] == '\0') {
            return "a choice is empty";
        }
        if (strlen(fields[i]) > BANK_CHOICE_MAX) {
            return "a choice is longer than 60 characters";
        }
    }
    if (!bank_parse_int(fields[5], 1, 4, &q->correct)) {
        return "correct index must be 1-4";
    }
    if (!bank_parse_int(fields[6], BANK_TIME_MIN_S, BANK_TIME_MAX_S, &q->time_limit_s)) {
        return "time_limit must be 5-60 seconds";
    }

    strcpy(q->text, fields[0]);          /* lengths checked above */
    for (i = 0; i < 4; i++) {
        strcpy(q->choices[i], fields[i + 1]);
    }
    return NULL;
}

/* Returns false if the title doesn't fit in cap. */
static bool bank_read_title(const char *line, char *title, size_t cap) {
    const char *start = line + strlen(TITLE_PREFIX);
    size_t len;

    while (*start == ' ' || *start == '\t') {
        start++;
    }
    len = strlen(start);
    while (len > 0 && (start[len - 1] == ' ' || start[len - 1] == '\t')) {
        len--;
    }
    if (len >= cap) {
        return false;
    }
    memcpy(title, start, len);
    title[len] = '\0';
    return true;
}

bool bank_parse(const char *text, const char *filename,
                QuestionBank *out, char *err, size_t err_len) {
    Fields fields;
    char line[BANK_LINE_CAP];
    const char *cursor = text;
    const char *why = NULL;
    bool have_header = false;
    int line_no = 0;
    int status;

    memset(out, 0, sizeof(*out));
    snprintf(out->title, sizeof(out->title), "%s", filename);
    if (strncmp(cursor, UTF8_BOM, 3) == 0) {
        cursor += 3;                     /* Excel adds this to UTF-8 CSVs */
    }

    while ((status = bank_next_line(&cursor, line, sizeof(line))) != 0) {
        line_no++;
        if (status < 0) {
            return bank_fail(err, err_len, filename, line_no, "line is too long");
        }
        if (line[0] == '\0') {
            continue;
        }
        if (line_no == 1 && strncmp(line, TITLE_PREFIX, strlen(TITLE_PREFIX)) == 0) {
            if (!bank_read_title(line, out->title, sizeof(out->title))) {
                return bank_fail(err, err_len, filename, line_no,
                                 "title is longer than %d characters", BANK_TITLE_MAX);
            }
            continue;
        }
        if (!have_header) {
            if (strcmp(line, BANK_HEADER) != 0) {
                return bank_fail(err, err_len, filename, line_no,
                                 "expected the header row \"%s\"", BANK_HEADER);
            }
            have_header = true;
            continue;
        }

        status = bank_split(line, fields, &why);
        if (status < 0) {
            return bank_fail(err, err_len, filename, line_no, "%s", why);
        }
        if (status != BANK_FIELDS) {
            return bank_fail(err, err_len, filename, line_no,
                             "expected 7 fields, found %d", status);
        }
        if (out->count == BANK_MAX_QUESTIONS) {
            return bank_fail(err, err_len, filename, line_no,
                             "more than %d questions", BANK_MAX_QUESTIONS);
        }
        why = bank_check_row(fields, &out->questions[out->count]);
        if (why != NULL) {
            return bank_fail(err, err_len, filename, line_no, "%s", why);
        }
        out->count++;
    }

    if (!have_header) {
        return bank_fail(err, err_len, filename, line_no > 0 ? line_no : 1,
                         "missing the header row");
    }
    if (out->count == 0) {
        return bank_fail(err, err_len, filename, line_no, "bank has no questions");
    }
    return true;
}

static const char *bank_basename(const char *path) {
    const char *name = path;
    const char *c;

    for (c = path; *c != '\0'; c++) {
        if (*c == '/' || *c == '\\') {
            name = c + 1;
        }
    }
    return name;
}

bool bank_load(const char *path, QuestionBank *out, char *err, size_t err_len) {
    FILE *file = fopen(path, "rb");
    char *text;
    long size;
    size_t got;
    bool ok;

    if (file == NULL) {
        return bank_fail(err, err_len, path, 0, "cannot open file");
    }
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0
            || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return bank_fail(err, err_len, path, 0, "cannot read file");
    }
    if (size > BANK_FILE_CAP) {
        fclose(file);
        return bank_fail(err, err_len, path, 0, "file is larger than 1 MB");
    }

    text = malloc((size_t)size + 1);
    if (text == NULL) {
        fclose(file);
        return bank_fail(err, err_len, path, 0, "out of memory");
    }
    got = fread(text, 1, (size_t)size, file);
    if (got != (size_t)size || ferror(file)) {
        fclose(file);
        free(text);
        return bank_fail(err, err_len, path, 0, "cannot read file");
    }
    fclose(file);
    text[got] = '\0';

    ok = bank_parse(text, bank_basename(path), out, err, err_len);
    free(text);
    return ok;
}
