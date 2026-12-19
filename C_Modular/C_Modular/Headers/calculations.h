/*
* Автор: Бердников Глеб
*/
#ifndef CALCULATIONS_H
#define CALCULATIONS_H

/*
* Модуль calculations: константы варианта 18, типы данных и функции
* расчёта индикатора Q, контроля состояния, разбора и чтения показаний X.
*/

#include <stddef.h>
#include <stdio.h>

#define PROJECT_VARIANT 18
#define MEASUREMENTS_NOMINAL 60
#define CONTROL_STATE_COUNT 3

#define Q_NOMINAL_DEFAULT 50.0
#define DQ_LIMIT_DEFAULT 10.0
#define X_NORMAL_MIN_DEFAULT 0.0
#define X_NORMAL_MAX_DEFAULT 8.0

#define X_SENSOR_MIN 0.0
#define X_SENSOR_MAX 30.0
#define X_DOMAIN_MIN (-1.0)

#define X_BREAK_NEGATIVE 0.0
#define X_BREAK_LINEAR 8.0

#define FORMULA_NEG_COEFF 6.0
#define FORMULA_NEG_SHIFT 1.0
#define FORMULA_NEG_OFFSET 5.0
#define FORMULA_LINEAR_SLOPE 2.0
#define FORMULA_LINEAR_CENTER 4.0
#define FORMULA_LINEAR_OFFSET 50.0
#define FORMULA_QUAD_COEFF 0.25
#define FORMULA_QUAD_OFFSET 55.0

#define LINE_BUFFER_SIZE 256
#define MAX_PATH_LENGTH 260

typedef enum {
	STATE_NORMAL = 0,     /* штатный режим: 0 <= X <= 8 и |Q - Q0| <= 10 */
	STATE_WARNING = 1,    /* отклонение X от штатного диапазона без сигнала */
	STATE_ALARM = 2       /* сигнал оперативного контроля: |Q - Q0| > 10 */
} ControlState;

typedef enum {
	READ_OK = 0,             /* запись корректна, X прочитан */
	READ_EOF = 1,            /* достигнут конец файла */
	READ_ERROR_SYNTAX = 2,   /* строка не является числом */
	READ_ERROR_TRAILING = 3, /* после числа есть лишние символы */
	READ_ERROR_NOT_FINITE = 4, /* получено нечисловое или бесконечное значение */
	READ_ERROR_DOMAIN = 5,   /* X вне области определения формулы */
	READ_ERROR_RANGE = 6,    /* X вне диапазона датчика */
	READ_ERROR_TOO_LONG = 7  /* строка не помещается в буфер чтения */
} ReadStatus;

typedef struct {
	double q_nominal;     /* номинальное значение индикатора Q0 */
	double dq_limit;      /* допустимое отклонение |Q - Q0| */
	double x_normal_min;  /* нижняя граница штатного диапазона X */
	double x_normal_max;  /* верхняя граница штатного диапазона X */
} ControlSettings;

/*
* Возвращает параметры контроля по умолчанию для варианта 18.
* Параметры: нет.
* Возвращаемое значение: структура ControlSettings со значениями по умолчанию.
*/
ControlSettings default_control_settings(void);

/*
* Проверяет согласованность параметров контроля.
* ptr_settings - указатель на проверяемую структуру ControlSettings.
* Возвращает 1, если параметры корректны, и 0 в противном случае.
*/
int validate_control_settings(const ControlSettings *ptr_settings);

/*
* Вычисляет индикатор технологического процесса Q по кусочной формуле.
* x - показание содержания примеси X в процентах.
* Возвращает Q(X); для X < -1 или нечислового X возвращает NAN.
*/
double calc_q(double x);

/*
* Определяет состояние процесса по X, Q и параметрам контроля.
* x - показание X; q - рассчитанный индикатор Q;
* ptr_settings - параметры контроля (Q0, порог, границы штатного режима).
* Возвращает состояние STATE_NORMAL, STATE_WARNING или STATE_ALARM.
*/
ControlState check_state(double x, double q, const ControlSettings *ptr_settings);

/*
* Возвращает текстовое название состояния процесса.
* state - код состояния ControlState.
* Возвращает строку с названием состояния; для неверного кода — "НЕИЗВЕСТНО".
*/
const char *state_name(ControlState state);

/*
* Возвращает название ветви кусочной формулы для заданного X.
* x - показание X.
* Возвращает строку с условием ветви или "нет" для недопустимого X.
*/
const char *q_branch_name(double x);

/*
* Строго разбирает строку как одно конечное число.
* ptr_text - строка для разбора; ptr_value - указатель для записи результата.
* Возвращает 1 при успехе и 0, если строка не является числом или не помещается в буфер.
*/
int parse_number(const char *ptr_text, double *ptr_value);

/*
* Последовательно читает из файла очередное корректное показание X.
* Пустые строки и строки с комментарием # пропускаются.
* ptr_stream - открытый входной поток;
* ptr_x - указатель для записи значения X;
* ptr_line_number - счётчик прочитанных строк (увеличивается для каждой строки файла).
* Возвращает READ_OK при успехе, READ_EOF в конце файла или код ошибки READ_ERROR_*.
*/
ReadStatus read_next_measurement(FILE *ptr_stream, double *ptr_x, int *ptr_line_number);

/*
* Возвращает текстовое пояснение к результату чтения записи.
* status - код ReadStatus.
* Возвращает строку с причиной ошибки или пояснением.
*/
const char *read_status_reason(ReadStatus status);

#endif
