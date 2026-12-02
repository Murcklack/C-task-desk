#include <stdio.h>
#include "board.h"

int main(void) {
    TaskBoard board;

    if (!board_init(&board)) {
        fprintf(stderr, "Ошибка инициализации доски\n");
        return 1;
    }

    if (!board_load_from_file(&board, "tasks.txt")) {
        fprintf(stderr, "Не удалось загрузить tasks.txt\n");
        board_free(&board);
        return 1;
    }

    view_print_board(&board);
    board_free(&board);
    return 0;
}