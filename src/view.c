#include <stdio.h>
#include "board.h"

void view_print_board(const TaskBoard *board) {
    (void)board;
    printf("[stub] view_print_board\n");
}

void view_print_by_priority(const TaskBoard *board) {
    (void)board;
    printf("[stub] view_print_by_priority\n");
}

void view_print_by_due_date(const TaskBoard *board) {
    (void)board;
    printf("[stub] view_print_by_due_date\n");
}

void view_print_overdue(const TaskBoard *board, const char *today_date) {
    (void)board;
    (void)today_date;
    printf("[stub] view_print_overdue\n");
}

bool view_export_board_report(const TaskBoard *board, const char *filename) {
    (void)board;
    (void)filename;
    return false;
}