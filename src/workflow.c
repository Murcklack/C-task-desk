#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "internal.h"

bool parse_number(const char *text, long min, long max, long *out) {
    /* strtol сам пропускает пробелы и принимает знак, нам это не нужно */
    if (!text || text[0] < '0' || text[0] > '9') {
        return false;
    }
    char *end = NULL;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno != 0 || *end != '\0' || value < min || value > max) {
        return false;
    }
    *out = value;
    return true;
}

static int days_in_month(long year, long month) {
    static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return (month == 2 && leap) ? 29 : days[month - 1];
}

bool is_valid_date(const char *date) {
    if (!date || strlen(date) != DATE_LEN || date[4] != '-' || date[7] != '-') {
        return false;
    }

    /* Разрезаем копию на три числа: "YYYY\0MM\0DD" */
    char copy[DATE_LEN + 1];
    memcpy(copy, date, sizeof(copy));
    copy[4] = '\0';
    copy[7] = '\0';

    long year = 0, month = 0, day = 0;
    return parse_number(copy, 1, 9999, &year)
        && parse_number(copy + 5, 1, 12, &month)
        && parse_number(copy + 8, 1, days_in_month(year, month), &day);
}

bool is_valid_title(const char *title) {
    if (!title) {
        return false;
    }
    size_t len = strlen(title);
    if (len == 0 || len >= TITLE_MAX || strspn(title, " ") == len) {
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        unsigned char ch = (unsigned char)title[i];
        if (ch == '|' || ch == 127 || (ch < 32 && ch != '\t')) {
            return false;
        }
    }
    return true;
}

bool board_add_task(TaskBoard *board, const char *title, TaskPriority priority, const char *due_date) {
    if (!board) {
        return false;
    }
    if (!is_valid_title(title)) {
        fprintf(stderr, "Заголовок пустой, слишком длинный или содержит '|'\n");
        return false;
    }
    if (priority != PRIO_LOW && priority != PRIO_MED && priority != PRIO_HIGH) {
        fprintf(stderr, "Некорректный приоритет\n");
        return false;
    }
    if (!is_valid_date(due_date)) {
        fprintf(stderr, "Некорректная дата, нужна существующая дата YYYY-MM-DD\n");
        return false;
    }

    int max_id = 0;
    for (size_t i = 0; i < board->count; ++i) {
        if (board->items[i].id > max_id) {
            max_id = board->items[i].id;
        }
    }
    if (max_id == INT_MAX) {
        fprintf(stderr, "Свободные номера задач закончились\n");
        return false;
    }

    Task task;
    task.id = max_id + 1;
    task.status = STATUS_TODO;
    task.priority = priority;
    snprintf(task.title, sizeof(task.title), "%s", title);
    snprintf(task.due_date, sizeof(task.due_date), "%s", due_date);
    return board_append(board, &task);
}

/*
 * Разрешены только переходы в соседнюю колонку:
 *   ToDo <-> Work <-> Done
 */
static bool is_allowed_move(TaskStatus from, TaskStatus to) {
    switch (from) {
        case STATUS_TODO: return to == STATUS_WORK;
        case STATUS_WORK: return to == STATUS_TODO || to == STATUS_DONE;
        case STATUS_DONE: return to == STATUS_WORK;
        default:          return false;
    }
}

bool board_move_task(TaskBoard *board, int id, TaskStatus next_status) {
    if (!board) {
        return false;
    }
    for (size_t i = 0; i < board->count; ++i) {
        Task *task = &board->items[i];
        if (task->id != id) {
            continue;
        }
        if (task->status == next_status) {
            fprintf(stderr, "Задача #%d уже в этой колонке\n", id);
            return false;
        }
        if (!is_allowed_move(task->status, next_status)) {
            fprintf(stderr, "Нельзя перепрыгнуть через колонку Work\n");
            return false;
        }
        task->status = next_status;
        return true;
    }
    fprintf(stderr, "Задача #%d не найдена\n", id);
    return false;
}
