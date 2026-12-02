#include "board.h"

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
    board->items = NULL;
    board->count = 0;
    board->capacity = 0;
}

bool board_load_from_file(TaskBoard *board, const char *filename) {
    (void)board;
    (void)filename;
    return true;
}

bool board_save_to_file(const TaskBoard *board, const char *filename) {
    (void)board;
    (void)filename;
    return true;
}