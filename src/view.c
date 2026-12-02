#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "board.h"

static const char *status_label(TaskStatus status) {
    switch (status) {
        case STATUS_TODO: return "ToDo";
        case STATUS_WORK: return "Work";
        case STATUS_DONE: return "Done";
        default:          return "Unknown";
    }
}

static const char *priority_label(TaskPriority prio) {
    switch (prio) {
        case PRIO_HIGH: return "HIGH";
        case PRIO_MED:  return "MED";
        case PRIO_LOW:  return "LOW";
        default:        return "UNK";
    }
}

static void current_date_iso(char out[DATE_LEN + 1]) {
    time_t now = time(NULL);
    struct tm tm_now;
#if defined(_WIN32)
    localtime_s(&tm_now, &now);
#else
    localtime_r(&now, &tm_now);
#endif
    strftime(out, DATE_LEN + 1, "%Y-%m-%d", &tm_now);
}

static const Task **build_ptr_array(const TaskBoard *board) {
    if (!board || board->count == 0 || !board->items) {
        return NULL;
    }
    const Task **arr = malloc(board->count * sizeof(const Task *));
    if (!arr) {
        return NULL;
    }
    for (size_t i = 0; i < board->count; ++i) {
        arr[i] = &board->items[i];
    }
    return arr;
}

static int cmp_by_priority_desc(const void *a, const void *b) {
    const Task *ta = *(const Task *const *)a;
    const Task *tb = *(const Task *const *)b;
    if (ta->priority != tb->priority) {
        return (int)tb->priority - (int)ta->priority; /* HIGH -> MED -> LOW */
    }
    int date_cmp = strcmp(ta->due_date, tb->due_date);
    if (date_cmp != 0) {
        return date_cmp;
    }
    return ta->id - tb->id;
}

static int cmp_by_due_date_asc(const void *a, const void *b) {
    const Task *ta = *(const Task *const *)a;
    const Task *tb = *(const Task *const *)b;
    int date_cmp = strcmp(ta->due_date, tb->due_date);
    if (date_cmp != 0) {
        return date_cmp;
    }
    if (ta->priority != tb->priority) {
        return (int)tb->priority - (int)ta->priority;
    }
    return ta->id - tb->id;
}

static void print_task_row(FILE *out, const Task *t) {
    fprintf(out, "#%-3d | %-4s | %-4s | %s | %s\n",
            t->id,
            status_label(t->status),
            priority_label(t->priority),
            t->due_date,
            t->title);
}

void view_print_board(const TaskBoard *board) {
    if (!board) {
        return;
    }

    const TaskStatus cols[3] = { STATUS_TODO, STATUS_WORK, STATUS_DONE };
    printf("\n==================== ДОСКА ЗАДАЧ ====================\n");

    for (size_t c = 0; c < 3; ++c) {
        printf("\n[%s]\n", status_label(cols[c]));
        size_t found = 0;
        for (size_t i = 0; i < board->count; ++i) {
            const Task *t = &board->items[i];
            if (t->status == cols[c]) {
                printf("  #%d (%s, до %s) — %s\n",
                       t->id,
                       priority_label(t->priority),
                       t->due_date,
                       t->title);
                found++;
            }
        }
        if (found == 0) {
            printf("  (пусто)\n");
        }
    }
    printf("=====================================================\n");
}

void view_print_by_priority(const TaskBoard *board) {
    if (!board || board->count == 0) {
        printf("Список задач пуст.\n");
        return;
    }

    const Task **arr = build_ptr_array(board);
    if (!arr) {
        fprintf(stderr, "Ошибка выделения памяти при сортировке\n");
        return;
    }

    qsort(arr, board->count, sizeof(const Task *), cmp_by_priority_desc);
    printf("\n--- Задачи по приоритету (HIGH -> LOW) ---\n");
    for (size_t i = 0; i < board->count; ++i) {
        print_task_row(stdout, arr[i]);
    }
    free(arr);
}

void view_print_by_due_date(const TaskBoard *board) {
    if (!board || board->count == 0) {
        printf("Список задач пуст.\n");
        return;
    }

    const Task **arr = build_ptr_array(board);
    if (!arr) {
        fprintf(stderr, "Ошибка выделения памяти при сортировке\n");
        return;
    }

    qsort(arr, board->count, sizeof(const Task *), cmp_by_due_date_asc);
    printf("\n--- Задачи по сроку выполнения ---\n");
    for (size_t i = 0; i < board->count; ++i) {
        print_task_row(stdout, arr[i]);
    }
    free(arr);
}

void view_print_overdue(const TaskBoard *board, const char *today_date) {
    if (!board) {
        return;
    }

    char ref_date[DATE_LEN + 1];
    if (today_date && strlen(today_date) == DATE_LEN) {
        snprintf(ref_date, sizeof(ref_date), "%s", today_date);
    } else {
        current_date_iso(ref_date);
    }

    printf("\n--- Просроченные задачи (срок < %s, не DONE) ---\n", ref_date);
    size_t overdue_count = 0;
    for (size_t i = 0; i < board->count; ++i) {
        const Task *t = &board->items[i];
        if (t->status != STATUS_DONE && strcmp(t->due_date, ref_date) < 0) {
            print_task_row(stdout, t);
            overdue_count++;
        }
    }
    if (overdue_count == 0) {
        printf("Просроченных задач нет.\n");
    }
}

bool view_export_board_report(const TaskBoard *board, const char *filename) {
    if (!board || !filename || filename[0] == '\0') {
        return false;
    }

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        return false;
    }

    char today[DATE_LEN + 1];
    current_date_iso(today);

    const TaskStatus cols[3] = { STATUS_TODO, STATUS_WORK, STATUS_DONE };
    size_t done_cnt = 0, overdue_cnt = 0;

    for (size_t i = 0; i < board->count; ++i) {
        const Task *t = &board->items[i];
        if (t->status == STATUS_DONE) {
            done_cnt++;
        } else if (strcmp(t->due_date, today) < 0) {
            overdue_cnt++;
        }
    }

    fprintf(fp, "ОТЧЕТ ПО ДОСКЕ ЗАДАЧ (дата: %s)\n", today);
    fprintf(fp, "Всего задач: %zu | Выполнено: %zu | Просрочено: %zu\n\n",
            board->count, done_cnt, overdue_cnt);

    for (size_t c = 0; c < 3; ++c) {
        fprintf(fp, "=== %s ===\n", status_label(cols[c]));
        size_t cnt = 0;
        for (size_t i = 0; i < board->count; ++i) {
            const Task *t = &board->items[i];
            if (t->status == cols[c]) {
                fprintf(fp, "#%d | %-4s | %s | %s\n",
                        t->id,
                        priority_label(t->priority),
                        t->due_date,
                        t->title);
                cnt++;
            }
        }
        if (cnt == 0) {
            fprintf(fp, "(нет задач)\n");
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return true;
}