#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"

#define TASKS_FILE "tasks.txt"
#define REPORT_FILE "board.txt"
#define INPUT_BUF_MAX 256

static void trim_newline(char *s) {
    if (!s) {
        return;
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static bool read_line(const char *prompt, char *buf, size_t size) {
    if (prompt) {
        printf("%s", prompt);
    }
    if (!fgets(buf, (int)size, stdin)) {
        return false;
    }
    trim_newline(buf);
    return true;
}

static bool read_int_in_range(const char *prompt, int min_val, int max_val, int *out) {
    char line[INPUT_BUF_MAX];
    if (!read_line(prompt, line, sizeof(line))) {
        return false;
    }
    if (line[0] == '\0') {
        return false;
    }

    errno = 0;
    char *endptr = NULL;
    long val = strtol(line, &endptr, 10);
    if (errno != 0 || endptr == line) {
        return false;
    }
    while (*endptr == ' ' || *endptr == '\t') {
        endptr++;
    }
    if (*endptr != '\0') {
        return false;
    }
    if (val < min_val || val > max_val) {
        return false;
    }

    *out = (int)val;
    return true;
}

static bool read_priority(TaskPriority *out_prio) {
    int p = 0;
    if (!read_int_in_range("Приоритет (1 - LOW, 2 - MED, 3 - HIGH): ", 1, 3, &p)) {
        return false;
    }
    if (p == 1) *out_prio = PRIO_LOW;
    else if (p == 2) *out_prio = PRIO_MED;
    else *out_prio = PRIO_HIGH;
    return true;
}

static bool read_status(TaskStatus *out_status) {
    int s = 0;
    if (!read_int_in_range("Колонка (1 - ToDo, 2 - Work, 3 - Done): ", 1, 3, &s)) {
        return false;
    }
    if (s == 1) *out_status = STATUS_TODO;
    else if (s == 2) *out_status = STATUS_WORK;
    else *out_status = STATUS_DONE;
    return true;
}

static void print_menu(void) {
    printf("\n=== МЕНЮ ДОСКИ ЗАДАЧ ===\n");
    printf("1. Показать доску (ToDo / Work / Done)\n");
    printf("2. Добавить задачу\n");
    printf("3. Перенести задачу в другую колонку\n");
    printf("4. Показать задачи по приоритету\n");
    printf("5. Показать задачи по сроку\n");
    printf("6. Показать просроченные задачи\n");
    printf("7. Выгрузить отчет в %s\n", REPORT_FILE);
    printf("8. Сохранить в %s\n", TASKS_FILE);
    printf("0. Выход (с сохранением)\n");
}

int main(void) {
    TaskBoard board;

    if (!board_init(&board)) {
        fprintf(stderr, "Ошибка инициализации доски\n");
        return 1;
    }

    if (!board_load_from_file(&board, TASKS_FILE)) {
        fprintf(stderr, "Предупреждение: не удалось загрузить %s, запущена пустая доска\n", TASKS_FILE);
    }

    bool running = true;
    while (running) {
        print_menu();
        int choice = -1;
        if (!read_int_in_range("Выберите пункт: ", 0, 8, &choice)) {
            printf("Некорректный ввод. Введите число от 0 до 8.\n");
            continue;
        }

        switch (choice) {
            case 1:
                view_print_board(&board);
                break;

            case 2: {
                char title[TITLE_MAX];
                char date[DATE_LEN + 1];
                TaskPriority prio;

                if (!read_line("Заголовок: ", title, sizeof(title)) || title[0] == '\0') {
                    printf("Заголовок не должен быть пустым.\n");
                    break;
                }
                if (!read_priority(&prio)) {
                    printf("Некорректный приоритет.\n");
                    break;
                }
                if (!read_line("Срок (YYYY-MM-DD): ", date, sizeof(date)) || strlen(date) != DATE_LEN) {
                    printf("Ожидается дата в формате YYYY-MM-DD.\n");
                    break;
                }

                if (board_add_task(&board, title, prio, date)) {
                    printf("Задача добавлена.\n");
                } else {
                    printf("Не удалось добавить задачу.\n");
                }
                break;
            }

            case 3: {
                int id = 0;
                TaskStatus next_status;
                if (!read_int_in_range("ID задачи: ", 1, INT_MAX, &id)) {
                    printf("Некорректный ID.\n");
                    break;
                }
                if (!read_status(&next_status)) {
                    printf("Некорректный статус.\n");
                    break;
                }
                if (board_move_task(&board, id, next_status)) {
                    printf("Задача #%d перенесена.\n", id);
                } else {
                    printf("Перенос не выполнен (проверьте ID и допустимость перехода).\n");
                }
                break;
            }

            case 4:
                view_print_by_priority(&board);
                break;

            case 5:
                view_print_by_due_date(&board);
                break;

            case 6:
                view_print_overdue(&board, NULL);
                break;

            case 7:
                if (view_export_board_report(&board, REPORT_FILE)) {
                    printf("Отчет сохранен в %s.\n", REPORT_FILE);
                } else {
                    printf("Ошибка записи отчета в %s.\n", REPORT_FILE);
                }
                break;

            case 8:
                if (board_save_to_file(&board, TASKS_FILE)) {
                    printf("Изменения сохранены в %s.\n", TASKS_FILE);
                } else {
                    printf("Ошибка сохранения в %s.\n", TASKS_FILE);
                }
                break;

            case 0:
                running = false;
                break;

            default:
                printf("Неизвестный пункт меню.\n");
                break;
        }
    }

    if (!board_save_to_file(&board, TASKS_FILE)) {
        fprintf(stderr, "Ошибка при сохранении %s перед выходом\n", TASKS_FILE);
    }

    board_free(&board);
    return 0;
}