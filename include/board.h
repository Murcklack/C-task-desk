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

/* Обнуляет поля доски (items = NULL, count = 0, capacity = 0)
 * перед началом работы. Возвращает false, если board == NULL. */
bool board_init(TaskBoard *board);

/* Освобождает динамическую память, занятую массивом задач,
 * и сбрасывает счётчики. Безопасно принимает NULL. */
void board_free(TaskBoard *board);

/* Загружает задачи из текстового файла в формате
 * "номер|статус|приоритет|срок|заголовок".
 * При ошибке чтения или разбора печатает сообщение и возвращает false,
 * не изменяя уже загруженное содержимое доски. Пустой файл — ошибка.
 * Возвращает true, если все строки успешно прочитаны. */
bool board_load_from_file(TaskBoard *board, const char *filename);

/* Сохраняет все задачи доски в файл в том же формате, что и загрузка.
 * Сначала пишет во временный файл и только потом заменяет им старый,
 * чтобы не потерять данные при сбое. Не перезаписывает файл, в котором
 * есть строки с ошибками. Возвращает false при ошибке аргументов или I/O. */
bool board_save_to_file(const TaskBoard *board, const char *filename);

/* workflow.c */

/* Добавляет новую задачу в колонку ToDo с очередным свободным id.
 * Проверяет заголовок (не пустой, помещается в Task.title, без '|')
 * и дату (существующая дата в формате YYYY-MM-DD).
 * Возвращает false при некорректных данных или нехватке памяти. */
bool board_add_task(TaskBoard *board, const char *title, TaskPriority priority, const char *due_date);

/* Переносит задачу с указанным id в колонку next_status.
 * Разрешены только переходы между соседними колонками: ToDo <-> Work <-> Done.
 * Возвращает false, если задача не найдена, уже находится в этой колонке
 * или переход недопустим. */
bool board_move_task(TaskBoard *board, int id, TaskStatus next_status);

/* view.c */

/* Печатает доску в консоль, разбив задачи по колонкам ToDo / Work / Done. */
void view_print_board(const TaskBoard *board);

/* Печатает все задачи, отсортированные по приоритету (HIGH -> MED -> LOW),
 * при равном приоритете — по сроку, затем по id. */
void view_print_by_priority(const TaskBoard *board);

/* Печатает все задачи, отсортированные по сроку (раньше — выше),
 * при равном сроке — по приоритету, затем по id. */
void view_print_by_due_date(const TaskBoard *board);

/* Печатает только невыполненные (не DONE) задачи, у которых срок
 * раньше today_date. Если today_date == NULL или не в формате YYYY-MM-DD,
 * используется текущая дата. */
void view_print_overdue(const TaskBoard *board, const char *today_date);

/* Записывает в файл отчёт: дата, сводка (всего / выполнено / просрочено)
 * и задачи по колонкам. Возвращает false, если доска/имя файла некорректны
 * или файл не удалось открыть на запись. */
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