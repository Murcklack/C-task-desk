#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "board.h"

static const char *status_name(TaskStatus status) {
    switch (status) {
        case STATUS_TODO: return "ToDo";
        case STATUS_WORK: return "Work";
        case STATUS_DONE: return "Done";
        default:          return "Unknown";
    }
}

static const char *priority_name(TaskPriority prio) {
    switch (prio) {
        case PRIO_HIGH: return "HIGH";
        case PRIO_MED:  return "MED";
        case PRIO_LOW:  return "LOW";
        default:        return "UNK";
    }
}

/* Сегодняшняя дата в виде YYYY-MM-DD */
static void today(char out[DATE_LEN + 1]) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    if (t == NULL) {
        snprintf(out, DATE_LEN + 1, "1970-01-01");
        return;
    }
    strftime(out, DATE_LEN + 1, "%Y-%m-%d", t);
}

static void print_task(FILE *out, const Task *t) {
    fprintf(out, "#%-3d | %-4s | %-4s | %s | %s\n",
            t->id,
            status_name(t->status),
            priority_name(t->priority),
            t->due_date,
            t->title);
}

/* Сортировка пузырьком по приоритету: HIGH, потом MED, потом LOW.
 * При одинаковом приоритете сначала идет более ранний срок, потом меньший id. */
static void sort_by_priority(Task *tasks, int count) {
    int i, j;

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1 - i; j++) {
            Task *a = &tasks[j];
            Task *b = &tasks[j + 1];
            int need_swap = 0;

            if (a->priority < b->priority) {
                need_swap = 1;
            } else if (a->priority == b->priority) {
                int cmp = strcmp(a->due_date, b->due_date);
                if (cmp > 0) {
                    need_swap = 1;
                } else if (cmp == 0 && a->id > b->id) {
                    need_swap = 1;
                }
            }

            if (need_swap) {
                Task tmp = *a;
                *a = *b;
                *b = tmp;
            }
        }
    }
}

/* Сортировка пузырьком по сроку: раньше — выше.
 * При одинаковом сроке сначала идет более высокий приоритет, потом меньший id. */
static void sort_by_date(Task *tasks, int count) {
    int i, j;

    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - 1 - i; j++) {
            Task *a = &tasks[j];
            Task *b = &tasks[j + 1];
            int need_swap = 0;
            int cmp = strcmp(a->due_date, b->due_date);

            if (cmp > 0) {
                need_swap = 1;
            } else if (cmp == 0) {
                if (a->priority < b->priority) {
                    need_swap = 1;
                } else if (a->priority == b->priority && a->id > b->id) {
                    need_swap = 1;
                }
            }

            if (need_swap) {
                Task tmp = *a;
                *a = *b;
                *b = tmp;
            }
        }
    }
}

/* Делаем копию задач, чтобы сортировать её, а не саму доску */
static Task *copy_tasks(const TaskBoard *board) {
    Task *copy;
    int i;

    copy = malloc(board->count * sizeof(Task));
    if (copy == NULL) {
        return NULL;
    }
    for (i = 0; i < (int)board->count; i++) {
        copy[i] = board->items[i];
    }
    return copy;
}

void view_print_board(const TaskBoard *board) {
    TaskStatus cols[3] = { STATUS_TODO, STATUS_WORK, STATUS_DONE };
    int c, i;

    if (board == NULL) {
        return;
    }

    printf("\n==================== ДОСКА ЗАДАЧ ====================");

    for (c = 0; c < 3; c++) {
        int found = 0;

        printf("\n[%s]\n", status_name(cols[c]));
        for (i = 0; i < (int)board->count; i++) {
            const Task *t = &board->items[i];

            if (t->status == cols[c]) {
                printf("  #%d (%s, до %s) — %s\n",
                       t->id,
                       priority_name(t->priority),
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
    Task *copy;
    int i;

    if (board == NULL || board->count == 0) {
        printf("Список задач пуст.\n");
        return;
    }

    copy = copy_tasks(board);
    if (copy == NULL) {
        printf("Ошибка выделения памяти при сортировке\n");
        return;
    }

    sort_by_priority(copy, (int)board->count);
    printf("\n--- Задачи по приоритету (HIGH -> LOW) ---\n");
    for (i = 0; i < (int)board->count; i++) {
        print_task(stdout, &copy[i]);
    }

    free(copy);
}

void view_print_by_due_date(const TaskBoard *board) {
    Task *copy;
    int i;

    if (board == NULL || board->count == 0) {
        printf("Список задач пуст.\n");
        return;
    }

    copy = copy_tasks(board);
    if (copy == NULL) {
        printf("Ошибка выделения памяти при сортировке\n");
        return;
    }

    sort_by_date(copy, (int)board->count);
    printf("\n--- Задачи по сроку выполнения ---\n");
    for (i = 0; i < (int)board->count; i++) {
        print_task(stdout, &copy[i]);
    }

    free(copy);
}

void view_print_overdue(const TaskBoard *board, const char *today_date) {
    char ref[DATE_LEN + 1];
    int i;
    int count = 0;

    if (board == NULL) {
        return;
    }

    if (today_date != NULL && strlen(today_date) == DATE_LEN) {
        snprintf(ref, sizeof(ref), "%s", today_date);
    } else {
        today(ref);
    }

    printf("\n--- Просроченные задачи (срок < %s, не DONE) ---\n", ref);
    for (i = 0; i < (int)board->count; i++) {
        const Task *t = &board->items[i];

        if (t->status != STATUS_DONE && strcmp(t->due_date, ref) < 0) {
            print_task(stdout, t);
            count++;
        }
    }

    if (count == 0) {
        printf("Просроченных задач нет.\n");
    }
}

bool view_export_board_report(const TaskBoard *board, const char *filename) {
    FILE *fp;
    char now[DATE_LEN + 1];
    TaskStatus cols[3] = { STATUS_TODO, STATUS_WORK, STATUS_DONE };
    int i, c;
    int done_count = 0;
    int overdue_count = 0;

    if (board == NULL || filename == NULL || filename[0] == '\0') {
        return false;
    }

    fp = fopen(filename, "w");
    if (fp == NULL) {
        return false;
    }

    today(now);

    for (i = 0; i < (int)board->count; i++) {
        const Task *t = &board->items[i];

        if (t->status == STATUS_DONE) {
            done_count++;
        } else if (strcmp(t->due_date, now) < 0) {
            overdue_count++;
        }
    }

    fprintf(fp, "ОТЧЕТ ПО ДОСКЕ ЗАДАЧ (дата: %s)\n", now);
    fprintf(fp, "Всего задач: %d | Выполнено: %d | Просрочено: %d\n\n",
            (int)board->count, done_count, overdue_count);

    for (c = 0; c < 3; c++) {
        TaskStatus status = cols[c];
        int count = 0;

        fprintf(fp, "=== %s ===\n", status_name(status));
        for (i = 0; i < (int)board->count; i++) {
            const Task *t = &board->items[i];

            if (t->status == status) {
                fprintf(fp, "#%d | %-4s | %s | %s\n",
                        t->id,
                        priority_name(t->priority),
                        t->due_date,
                        t->title);
                count++;
            }
        }
        if (count == 0) {
            fprintf(fp, "(нет задач)\n");
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return true;
}
