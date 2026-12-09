#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "internal.h"

/*
 * Формат строки tasks.txt:
 *   номер|статус|приоритет|срок|заголовок
 */

#define LINE_MAX_LEN 512
#define FIELD_COUNT 5
#define PATH_MAX_LEN 512

/* Порядок совпадает со значениями TaskStatus и TaskPriority */
static const char *const STATUS_NAMES[] = { "TODO", "WORK", "DONE" };
static const char *const PRIO_NAMES[] = { "LOW", "MED", "HIGH" };

typedef enum {
    LINE_OK,
    LINE_EOF,
    LINE_TOO_LONG,
    LINE_HAS_NUL
} LineResult;

bool board_init(TaskBoard *board) {
    if (!board) {
        return false;
    }
    board->items = NULL;
    board->count = 0;
    board->capacity = 0;
    return true;
}

void board_free(TaskBoard *board) {
    if (!board) {
        return;
    }
    free(board->items);
    board_init(board);
}

bool board_append(TaskBoard *board, const Task *task) {
    if (board->count == board->capacity) {
        size_t capacity = board->capacity ? board->capacity * 2 : 8;
        Task *items = realloc(board->items, capacity * sizeof(*items));
        if (!items) {
            return false;
        }
        board->items = items;
        board->capacity = capacity;
    }
    board->items[board->count++] = *task;
    return true;
}

/* Читает одну строку целиком, без '\n' и '\r' */
static LineResult read_file_line(FILE *file, char *buf, size_t size) {
    size_t len = 0;
    bool too_long = false;
    bool has_nul = false;
    int ch;

    while ((ch = fgetc(file)) != EOF && ch != '\n') {
        if (ch == '\0') {
            has_nul = true;
        }
        if (len + 1 < size) {
            buf[len++] = (char)ch;
        } else {
            too_long = true;
        }
    }

    if (ch == EOF && len == 0) {
        return LINE_EOF;
    }
    if (len > 0 && buf[len - 1] == '\r') {
        len--;
    }
    buf[len] = '\0';

    if (too_long) {
        return LINE_TOO_LONG;
    }
    return has_nul ? LINE_HAS_NUL : LINE_OK;
}

/* Убирает пробелы и табы по краям строки (изменяет её на месте) */
static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
    return s;
}

static int find_name(const char *text, const char *const names[], int count) {
    for (int i = 0; i < count; ++i) {
        if (strcmp(text, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

/* Разбирает строку файла. Возвращает NULL или описание ошибки. */
static const char *parse_task(char *line, Task *task) {
    char *fields[FIELD_COUNT];
    size_t count = 1;
    fields[0] = line;

    for (char *p = line; *p != '\0'; ++p) {
        if (*p == '|') {
            if (count == FIELD_COUNT) {
                return "слишком много полей (нужно 5)";
            }
            *p = '\0';
            fields[count++] = p + 1;
        }
    }
    if (count != FIELD_COUNT) {
        return "не хватает полей (нужно 5)";
    }
    for (size_t i = 0; i < FIELD_COUNT; ++i) {
        fields[i] = trim(fields[i]);
    }

    long id = 0;
    if (!parse_number(fields[0], 1, INT_MAX, &id)) {
        return "некорректный номер задачи";
    }
    int status = find_name(fields[1], STATUS_NAMES, 3);
    if (status < 0) {
        return "некорректный статус (TODO, WORK или DONE)";
    }
    int priority = find_name(fields[2], PRIO_NAMES, 3);
    if (priority < 0) {
        return "некорректный приоритет (LOW, MED или HIGH)";
    }
    if (!is_valid_date(fields[3])) {
        return "некорректная дата (нужна YYYY-MM-DD)";
    }
    if (!is_valid_title(fields[4])) {
        return "пустой, слишком длинный или недопустимый заголовок";
    }

    task->id = (int)id;
    task->status = (TaskStatus)status;
    task->priority = (TaskPriority)priority;
    snprintf(task->due_date, sizeof(task->due_date), "%s", fields[3]);
    snprintf(task->title, sizeof(task->title), "%s", fields[4]);
    return NULL;
}

static bool has_id(const TaskBoard *board, int id) {
    for (size_t i = 0; i < board->count; ++i) {
        if (board->items[i].id == id) {
            return true;
        }
    }
    return false;
}

/*
 * Читает все задачи из открытого файла в пустую доску.
 * Пустые строки пропускаются. На первой ошибке чтение прекращается.
 * verbose - печатать ли сообщения об ошибках.
 */
static bool read_tasks(FILE *file, const char *filename, TaskBoard *board, bool verbose) {
    char line[LINE_MAX_LEN];
    size_t line_no = 0;
    LineResult result;

    while ((result = read_file_line(file, line, sizeof(line))) != LINE_EOF) {
        line_no++;
        char *text = line;
        /* Блокнот в Windows может добавить в начало файла метку UTF-8 (BOM) */
        if (line_no == 1 && strncmp(text, "\xEF\xBB\xBF", 3) == 0) {
            text += 3;
        }

        const char *error = NULL;
        Task task;

        if (result == LINE_TOO_LONG) {
            error = "слишком длинная строка";
        } else if (result == LINE_HAS_NUL) {
            error = "в строке есть нулевой байт";
        } else if (text[strspn(text, " \t")] == '\0') {
            continue;
        } else {
            error = parse_task(text, &task);
            if (!error && has_id(board, task.id)) {
                error = "номер задачи повторяется";
            }
            if (!error && !board_append(board, &task)) {
                error = "не хватает памяти";
            }
        }

        if (error) {
            if (verbose) {
                fprintf(stderr, "%s, строка %zu: %s\n", filename, line_no, error);
            }
            return false;
        }
    }

    if (ferror(file)) {
        if (verbose) {
            fprintf(stderr, "%s: ошибка чтения\n", filename);
        }
        return false;
    }
    return true;
}

bool board_load_from_file(TaskBoard *board, const char *filename) {
    if (!board || !filename) {
        return false;
    }

    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "%s: не удалось открыть: %s\n", filename, strerror(errno));
        return false;
    }

    /* Читаем во временную доску: при ошибке основная не меняется */
    TaskBoard loaded;
    board_init(&loaded);
    bool ok = read_tasks(file, filename, &loaded, true);
    fclose(file);

    if (ok && loaded.count == 0) {
        fprintf(stderr, "%s: файл пуст, задач нет\n", filename);
        ok = false;
    }
    if (!ok) {
        board_free(&loaded);
        return false;
    }

    board_free(board);
    *board = loaded;
    return true;
}

/*
 * Можно ли перезаписать файл. Нельзя, если в нём есть строки, которые
 * мы не смогли разобрать: иначе сохранение молча уничтожило бы их.
 */
static bool can_overwrite(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        return errno == ENOENT;
    }
    TaskBoard old;
    board_init(&old);
    bool ok = read_tasks(file, filename, &old, false);
    fclose(file);
    board_free(&old);
    return ok;
}

bool board_save_to_file(const TaskBoard *board, const char *filename) {
    if (!board || !filename) {
        return false;
    }
    if (!can_overwrite(filename)) {
        fprintf(stderr, "%s: в файле есть ошибки или он недоступен, "
                        "перезапись отменена\n", filename);
        return false;
    }

    /* Пишем во временный файл, чтобы при сбое не потерять старый */
    char tmp_name[PATH_MAX_LEN];
    int len = snprintf(tmp_name, sizeof(tmp_name), "%s.tmp", filename);
    if (len < 0 || (size_t)len >= sizeof(tmp_name)) {
        return false;
    }

    FILE *file = fopen(tmp_name, "w");
    if (!file) {
        fprintf(stderr, "%s: не удалось создать: %s\n", tmp_name, strerror(errno));
        return false;
    }

    bool ok = true;
    for (size_t i = 0; ok && i < board->count; ++i) {
        const Task *t = &board->items[i];
        ok = fprintf(file, "%d|%s|%s|%s|%s\n", t->id, STATUS_NAMES[t->status],
                     PRIO_NAMES[t->priority], t->due_date, t->title) > 0;
    }
    if (fclose(file) != 0) {
        ok = false;
    }

#ifdef _WIN32
    /* В Windows rename не заменяет существующий файл */
    if (ok) {
        remove(filename);
    }
#endif
    if (ok && rename(tmp_name, filename) != 0) {
        ok = false;
    }
    if (!ok) {
        fprintf(stderr, "%s: не удалось сохранить\n", filename);
#ifndef _WIN32
        remove(tmp_name);
#endif
    }
    return ok;
}
