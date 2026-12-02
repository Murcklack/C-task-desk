#ifndef BOARD_H
#define BOARD_H

#include <stddef.h>
#include <stdbool.h>

#define TITLE_MAX 128
#define DATE_LEN 10

typedef enum {
    STATUS_TODO = 0,
    STATUS_WORK = 1,
    STATUS_DONE = 2
} TaskStatus;

typedef enum {
    PRIO_LOW = 0,
    PRIO_MED = 1,
    PRIO_HIGH = 2
} TaskPriority;

typedef struct {
    int id;
    char title[TITLE_MAX];
    TaskStatus status;
    TaskPriority priority;
    char due_date[DATE_LEN + 1];
} Task;

typedef struct {
    Task *items;
    size_t count;
    size_t capacity;
} TaskBoard;

/* storage.c */
bool board_init(TaskBoard *board);
void board_free(TaskBoard *board);
bool board_load_from_file(TaskBoard *board, const char *filename);
bool board_save_to_file(const TaskBoard *board, const char *filename);

/* workflow.c */
bool board_add_task(TaskBoard *board, const char *title, TaskPriority priority, const char *due_date);
bool board_move_task(TaskBoard *board, int id, TaskStatus next_status);

/* view.c */
void view_print_board(const TaskBoard *board);
void view_print_by_priority(const TaskBoard *board);
void view_print_by_due_date(const TaskBoard *board);
void view_print_overdue(const TaskBoard *board, const char *today_date);
bool view_export_board_report(const TaskBoard *board, const char *filename);

#endif