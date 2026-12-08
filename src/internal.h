#ifndef INTERNAL_H
#define INTERNAL_H

/* Общие функции storage.c и workflow.c */

#include "board.h"

/* Число из одних цифр в диапазоне [min, max] */
bool parse_number(const char *text, long min, long max, long *out);

/* Существующая дата в формате YYYY-MM-DD */
bool is_valid_date(const char *date);

/* Непустой, помещается в Task.title, без '|' и управляющих символов */
bool is_valid_title(const char *title);

/* Добавляет копию задачи в конец массива, при нехватке места расширяет его */
bool board_append(TaskBoard *board, const Task *task);

#endif
