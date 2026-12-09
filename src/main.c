#include <stdio.h>
#include <string.h>
#include "board.h"

#define TASKS_FILE "tasks.txt"
#define REPORT_FILE "board.txt"
#define LINE_SIZE 256

/* Убираем перевод строки в конце */
static void trim_newline(char *s) {
    int len = (int)strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

/* Читаем строку. Возвращаем 0, если строки нет */
static int read_line(const char *prompt, char *buf, int size) {
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (fgets(buf, size, stdin) == NULL) {
        return 0;
    }
    trim_newline(buf);
    return 1;
}

/* Читаем целое число. Возвращаем 0, если это не число */
static int read_int(const char *prompt, int *value) {
    char line[LINE_SIZE];
    char extra;

    if (!read_line(prompt, line, sizeof(line))) {
        return 0;
    }
    /* "%d %c" не даст прочитать "12abc" как число 12 */
    if (sscanf(line, "%d %c", value, &extra) != 1) {
        return 0;
    }
    return 1;
}

/* Спрашиваем приоритет: 1, 2 или 3 */
static int read_priority(TaskPriority *prio) {
    int p;

    if (!read_int("Приоритет (1 - LOW, 2 - MED, 3 - HIGH): ", &p)) {
        return 0;
    }
    if (p == 1) {
        *prio = PRIO_LOW;
    } else if (p == 2) {
        *prio = PRIO_MED;
    } else if (p == 3) {
        *prio = PRIO_HIGH;
    } else {
        return 0;
    }
    return 1;
}

/* Спрашиваем колонку: 1, 2 или 3 */
static int read_status(TaskStatus *status) {
    int s;

    if (!read_int("Колонка (1 - ToDo, 2 - Work, 3 - Done): ", &s)) {
        return 0;
    }
    if (s == 1) {
        *status = STATUS_TODO;
    } else if (s == 2) {
        *status = STATUS_WORK;
    } else if (s == 3) {
        *status = STATUS_DONE;
    } else {
        return 0;
    }
    return 1;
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
    int running = 1;

    if (!board_init(&board)) {
        fprintf(stderr, "Ошибка инициализации доски\n");
        return 1;
    }

    if (!board_load_from_file(&board, TASKS_FILE)) {
        fprintf(stderr, "Предупреждение: не удалось загрузить %s, запущена пустая доска\n", TASKS_FILE);
    }

    while (running) {
        int choice;

        print_menu();
        if (!read_int("Выберите пункт: ", &choice) || choice < 0 || choice > 8) {
            printf("Некорректный ввод. Введите число от 0 до 8.\n");
            continue;
        }

        if (choice == 1) {
            view_print_board(&board);

        } else if (choice == 2) {
            char title[TITLE_MAX];
            char date[DATE_LEN + 1];
            TaskPriority prio;

            if (!read_line("Заголовок: ", title, sizeof(title)) || title[0] == '\0') {
                printf("Заголовок не должен быть пустым.\n");
                continue;
            }
            if (!read_priority(&prio)) {
                printf("Некорректный приоритет.\n");
                continue;
            }
            if (!read_line("Срок (YYYY-MM-DD): ", date, sizeof(date)) || strlen(date) != DATE_LEN) {
                printf("Ожидается дата в формате YYYY-MM-DD.\n");
                continue;
            }

            if (board_add_task(&board, title, prio, date)) {
                printf("Задача добавлена.\n");
            } else {
                printf("Не удалось добавить задачу.\n");
            }

        } else if (choice == 3) {
            int id;
            TaskStatus status;

            if (!read_int("ID задачи: ", &id) || id < 1) {
                printf("Некорректный ID.\n");
                continue;
            }
            if (!read_status(&status)) {
                printf("Некорректный статус.\n");
                continue;
            }

            if (board_move_task(&board, id, status)) {
                printf("Задача #%d перенесена.\n", id);
            } else {
                printf("Перенос не выполнен (проверьте ID и допустимость перехода).\n");
            }

        } else if (choice == 4) {
            view_print_by_priority(&board);

        } else if (choice == 5) {
            view_print_by_due_date(&board);

        } else if (choice == 6) {
            view_print_overdue(&board, NULL);

        } else if (choice == 7) {
            if (view_export_board_report(&board, REPORT_FILE)) {
                printf("Отчет сохранен в %s.\n", REPORT_FILE);
            } else {
                printf("Ошибка записи отчета в %s.\n", REPORT_FILE);
            }

        } else if (choice == 8) {
            if (board_save_to_file(&board, TASKS_FILE)) {
                printf("Изменения сохранены в %s.\n", TASKS_FILE);
            } else {
                printf("Ошибка сохранения в %s.\n", TASKS_FILE);
            }

        } else if (choice == 0) {
            running = 0;
        }
    }

    if (!board_save_to_file(&board, TASKS_FILE)) {
        fprintf(stderr, "Ошибка при сохранении %s перед выходом\n", TASKS_FILE);
    }

    board_free(&board);
    return 0;
}
