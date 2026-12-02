#include "board.h"

bool board_add_task(TaskBoard *board, const char *title, TaskPriority priority, const char *due_date) {
    (void)board;
    (void)title;
    (void)priority;
    (void)due_date;
    return false;
}

bool board_move_task(TaskBoard *board, int id, TaskStatus next_status) {
    (void)board;
    (void)id;
    (void)next_status;
    return false;
}