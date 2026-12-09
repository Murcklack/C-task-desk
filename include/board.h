#ifndef BOARD_H // Защита, если препроцессор увидит, 
                // что BOARD_H определён, то он пропустит содержимое,
                // чтобы компилятор не ругался 
#define BOARD_H

#include <stddef.h>
#include <stdbool.h>

#define TITLE_MAX 128
#define DATE_LEN 10

typedef enum {
    STATUS_TODO = 0,
    STATUS_WORK = 1,
    STATUS_DONE = 2
} TaskStatus; // typedef используем чтобы не писать потом enum постоянно

typedef enum {
    PRIO_LOW = 0,
    PRIO_MED = 1,
    PRIO_HIGH = 2
} TaskPriority;

typedef struct { // структура 1 карточки
    int id;
    char title[TITLE_MAX];
    TaskStatus status;
    TaskPriority priority;
    char due_date[DATE_LEN + 1]; // +1 под /0 
} Task;

typedef struct { // структура всей доски
    Task *items;
    size_t count;
    size_t capacity;
} TaskBoard;

// Прототипы функций

/* storage.c */
bool board_init(TaskBoard *board); // Обнуление полей структуры перед началом работы
void board_free(TaskBoard *board); // Освобождение динамической памяти и сброс счётчиков
bool board_load_from_file(TaskBoard *board, const char *filename); // Чтение
bool board_save_to_file(const TaskBoard *board, const char *filename); // Запись

/* workflow.c */
bool board_add_task(TaskBoard *board, const char *title, TaskPriority priority, const char *due_date); // Создать задачу
bool board_move_task(TaskBoard *board, int id, TaskStatus next_status); // Переместить здачу в новую колонку

/* view.c */
void view_print_board(const TaskBoard *board);
void view_print_by_priority(const TaskBoard *board);
void view_print_by_due_date(const TaskBoard *board);
void view_print_overdue(const TaskBoard *board, const char *today_date);
bool view_export_board_report(const TaskBoard *board, const char *filename);

/* Общие функции storage.c и workflow.c */
/* Число из одних цифр в диапазоне [min, max] */
bool parse_number(const char *text, long min, long max, long *out);
/* Существующая дата в формате YYYY-MM-DD */
bool is_valid_date(const char *date);
/* Непустой, помещается в Task.title, без '|' и управляющих символов */
bool is_valid_title(const char *title);
/* Добавляет копию задачи в конец массива, при нехватке места расширяет его */
bool board_append(TaskBoard *board, const Task *task);

#endif