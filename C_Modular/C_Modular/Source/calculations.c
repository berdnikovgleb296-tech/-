/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля calculations: расчёт Q, контроль состояния,
* строгий разбор чисел и последовательное чтение показаний из файла.
*/

#include "calculations.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define UTF8_BOM_BYTE_1 0xEF
#define UTF8_BOM_BYTE_2 0xBB
#define UTF8_BOM_BYTE_3 0xBF

static void trim_in_place(char *ptr_text);
static int has_number_syntax(const char *ptr_text);
static ReadStatus parse_measurement_text(const char *ptr_text, double *ptr_value);

/*
* Удаляет ведущие и замыкающие пробельные символы из строки.
* ptr_text - изменяемая строка; результат записывается в ту же память.
* Возвращаемое значение: нет. Побочный эффект: изменяет строку ptr_text.
*/
static void trim_in_place(char *ptr_text)
{
	char *ptr_start = ptr_text;
	size_t length = 0;

	while (*ptr_start != '\0' && isspace((unsigned char)*ptr_start)) {
		ptr_start++;
	}
	if (ptr_start != ptr_text) {
		memmove(ptr_text, ptr_start, strlen(ptr_start) + 1);
	}
	length = strlen(ptr_text);
	while (length > 0 && isspace((unsigned char)ptr_text[length - 1])) {
		ptr_text[--length] = '\0';
	}
}

/*
* Проверяет, что строка полностью соответствует записи десятичного числа.
* ptr_text - проверяемая строка без пробелов по краям.
* Возвращает 1 для чисел вида [+-]цифры[.цифры][e[+-]цифры] и 0 иначе.
*/
static int has_number_syntax(const char *ptr_text)
{
	int digits = 0;

	if (*ptr_text == '+' || *ptr_text == '-') {
		ptr_text++;
	}
	while (isdigit((unsigned char)*ptr_text)) {
		digits++;
		ptr_text++;
	}
	if (*ptr_text == '.') {
		ptr_text++;
		while (isdigit((unsigned char)*ptr_text)) {
			digits++;
			ptr_text++;
		}
	}
	if (digits == 0) {
		return 0;
	}
	if (*ptr_text == 'e' || *ptr_text == 'E') {
		ptr_text++;
		if (*ptr_text == '+' || *ptr_text == '-') {
			ptr_text++;
		}
		if (!isdigit((unsigned char)*ptr_text)) {
			return 0;
		}
		while (isdigit((unsigned char)*ptr_text)) {
			ptr_text++;
		}
	}
	return *ptr_text == '\0';
}

/*
* Разбирает строку записи измерения и проверяет значение X.
* ptr_text - строка из файла без пробелов по краям;
* ptr_value - указатель для записи разобранного числа.
* Возвращает READ_OK, READ_ERROR_SYNTAX, READ_ERROR_TRAILING,
* READ_ERROR_NOT_FINITE, READ_ERROR_DOMAIN или READ_ERROR_RANGE.
*/
static ReadStatus parse_measurement_text(const char *ptr_text, double *ptr_value)
{
	char buffer[LINE_BUFFER_SIZE];
	char *ptr_end = NULL;
	char *ptr_tail = NULL;
	double parsed = 0.0;

	if (strlen(ptr_text) >= sizeof(buffer)) {
		return READ_ERROR_TOO_LONG;
	}
	strcpy(buffer, ptr_text);
	trim_in_place(buffer);
	if (buffer[0] == '\0') {
		return READ_ERROR_SYNTAX;
	}

	errno = 0;
	parsed = strtod(buffer, &ptr_end);
	if (ptr_end == buffer) {
		return READ_ERROR_SYNTAX;
	}

	ptr_tail = ptr_end;
	while (*ptr_tail != '\0' && isspace((unsigned char)*ptr_tail)) {
		ptr_tail++;
	}
	if (*ptr_tail != '\0') {
		return READ_ERROR_TRAILING;
	}
	if (!has_number_syntax(buffer)) {
		if (!isfinite(parsed)) {
			return READ_ERROR_NOT_FINITE;
		}
		return READ_ERROR_SYNTAX;
	}
	if (!isfinite(parsed)) {
		return READ_ERROR_NOT_FINITE;
	}

	*ptr_value = parsed;
	if (parsed < X_DOMAIN_MIN) {
		return READ_ERROR_DOMAIN;
	}
	if (parsed > X_SENSOR_MAX) {
		return READ_ERROR_RANGE;
	}
	return READ_OK;
}

/*
* Возвращает параметры контроля по умолчанию для варианта 18.
* Параметры: нет.
* Возвращаемое значение: структура ControlSettings со значениями по умолчанию.
*/
ControlSettings default_control_settings(void)
{
	ControlSettings ptr_settings;

	ptr_settings.q_nominal = Q_NOMINAL_DEFAULT;
	ptr_settings.dq_limit = DQ_LIMIT_DEFAULT;
	ptr_settings.x_normal_min = X_NORMAL_MIN_DEFAULT;
	ptr_settings.x_normal_max = X_NORMAL_MAX_DEFAULT;
	return ptr_settings;
}

/*
* Проверяет согласованность параметров контроля.
* ptr_settings - указатель на проверяемую структуру ControlSettings.
* Возвращает 1, если параметры конечны, порог неотрицателен, границы
* упорядочены и входят в область [-1; 30], и 0 в противном случае.
*/
int validate_control_settings(const ControlSettings *ptr_settings)
{
	if (ptr_settings == NULL) {
		return 0;
	}
	if (!isfinite(ptr_settings->q_nominal) || !isfinite(ptr_settings->dq_limit) ||
		!isfinite(ptr_settings->x_normal_min) || !isfinite(ptr_settings->x_normal_max)) {
		return 0;
	}
	if (ptr_settings->dq_limit < 0.0) {
		return 0;
	}
	if (ptr_settings->x_normal_min >= ptr_settings->x_normal_max) {
		return 0;
	}
	if (ptr_settings->x_normal_min < X_DOMAIN_MIN || ptr_settings->x_normal_max > X_SENSOR_MAX) {
		return 0;
	}
	return 1;
}

/*
* Вычисляет индикатор технологического процесса Q по кусочной формуле:
* X < 0: 6*sqrt(X+1)+5; 0 <= X <= 8: 2*(X-4)+50; X > 8: 0.25*(X-8)^2+55.
* x - показание содержания примеси X в процентах.
* Возвращает Q(X); для X < -1 или нечислового X возвращает NAN.
*/
double calc_q(double x)
{
	double offset = 0.0;

	if (!isfinite(x) || x < X_DOMAIN_MIN) {
		return NAN;
	}
	if (x < X_BREAK_NEGATIVE) {
		return FORMULA_NEG_COEFF * sqrt(x + FORMULA_NEG_SHIFT) + FORMULA_NEG_OFFSET;
	}
	if (x <= X_BREAK_LINEAR) {
		return FORMULA_LINEAR_SLOPE * (x - FORMULA_LINEAR_CENTER) + FORMULA_LINEAR_OFFSET;
	}
	offset = x - X_BREAK_LINEAR;
	return FORMULA_QUAD_COEFF * offset * offset + FORMULA_QUAD_OFFSET;
}

/*
* Определяет состояние процесса по X, Q и параметрам контроля.
* x - показание X; q - рассчитанный индикатор Q;
* ptr_settings - параметры контроля.
* Возвращает STATE_ALARM при |Q-Q0| > порога, STATE_WARNING при выходе X
* за штатный диапазон и STATE_NORMAL в остальных случаях.
*/
ControlState check_state(double x, double q, const ControlSettings *ptr_settings)
{
	if (ptr_settings == NULL || !isfinite(x) || !isfinite(q)) {
		return STATE_ALARM;
	}
	if (fabs(q - ptr_settings->q_nominal) > ptr_settings->dq_limit) {
		return STATE_ALARM;
	}
	if (x < ptr_settings->x_normal_min || x > ptr_settings->x_normal_max) {
		return STATE_WARNING;
	}
	return STATE_NORMAL;
}

/*
* Возвращает текстовое название состояния процесса.
* state - код состояния ControlState.
* Возвращает строку с названием состояния; для неверного кода — "НЕИЗВЕСТНО".
*/
const char *state_name(ControlState state)
{
	switch (state) {
		/* штатный технологический режим */
		case STATE_NORMAL:
			return "НОРМА";
		/* отклонение от штатного диапазона X */
		case STATE_WARNING:
			return "ПРЕДУПРЕЖДЕНИЕ";
		/* сигнал оперативного контроля */
		case STATE_ALARM:
			return "ТРЕВОГА";
		/* значение вне перечисления ControlState */
		default:
			return "НЕИЗВЕСТНО";
	}
}

/*
* Возвращает название ветви кусочной формулы для заданного X.
* x - показание X.
* Возвращает строку с условием ветви или "нет" для недопустимого X.
*/
const char *q_branch_name(double x)
{
	if (!isfinite(x) || x < X_DOMAIN_MIN) {
		return "нет";
	}
	if (x < X_BREAK_NEGATIVE) {
		return "X < 0";
	}
	if (x <= X_BREAK_LINEAR) {
		return "0 <= X <= 8";
	}
	return "X > 8";
}

/*
* Строго разбирает строку как одно конечное число.
* ptr_text - строка для разбора; ptr_value - указатель для записи результата.
* Возвращает 1 при успехе и 0, если строка не является числом или не помещается в буфер.
*/
int parse_number(const char *ptr_text, double *ptr_value)
{
	char buffer[LINE_BUFFER_SIZE];
	char *ptr_end = NULL;
	double parsed = 0.0;

	if (ptr_text == NULL || ptr_value == NULL || strlen(ptr_text) >= sizeof(buffer)) {
		return 0;
	}
	strcpy(buffer, ptr_text);
	trim_in_place(buffer);
	if (buffer[0] == '\0' || !has_number_syntax(buffer)) {
		return 0;
	}

	errno = 0;
	parsed = strtod(buffer, &ptr_end);
	if (ptr_end == buffer || *ptr_end != '\0' || !isfinite(parsed)) {
		return 0;
	}
	*ptr_value = parsed;
	return 1;
}

/*
* Последовательно читает из файла очередное корректное показание X.
* Пустые строки и строки с комментарием # пропускаются.
* ptr_stream - открытый входной поток;
* x - указатель для записи значения X;
* ptr_line_number - счётчик прочитанных строк (увеличивается для каждой строки файла).
* Возвращает READ_OK, READ_EOF или код ошибки READ_ERROR_*.
* Побочный эффект: изменяет позицию чтения в ptr_stream и значение *ptr_line_number.
*/
ReadStatus read_next_measurement(FILE *ptr_stream, double *ptr_x, int *ptr_line_number)
{
	char line[LINE_BUFFER_SIZE];
	char *ptr_text = NULL;
	ReadStatus status = READ_OK;
	int has_newline = 0;
	int ch = 0;

	if (ptr_stream == NULL || ptr_x == NULL || ptr_line_number == NULL) {
		return READ_EOF;
	}

	while (fgets(line, sizeof(line), ptr_stream) != NULL) {
		(*ptr_line_number)++;
		has_newline = strchr(line, '\n') != NULL;
		if (!has_newline && !feof(ptr_stream)) {
			while ((ch = fgetc(ptr_stream)) != '\n' && ch != EOF) {
			}
			return READ_ERROR_TOO_LONG;
		}

		ptr_text = line;
		if (*ptr_line_number == 1 && (unsigned char)ptr_text[0] == UTF8_BOM_BYTE_1 &&
			(unsigned char)ptr_text[1] == UTF8_BOM_BYTE_2 &&
			(unsigned char)ptr_text[2] == UTF8_BOM_BYTE_3) {
			ptr_text += 3;
		}
		trim_in_place(ptr_text);
		if (ptr_text[0] == '\0' || ptr_text[0] == '#') {
			continue;
		}

		status = parse_measurement_text(ptr_text, ptr_x);
		return status;
	}

	return READ_EOF;
}

/*
* Возвращает текстовое пояснение к результату чтения записи.
* status - код ReadStatus.
* Возвращает строку с причиной ошибки или пояснением.
*/
const char *read_status_reason(ReadStatus status)
{
	switch (status) {
		/* запись успешно прочитана */
		case READ_OK:
			return "запись корректна";
		/* достигнут конец файла */
		case READ_EOF:
			return "конец файла";
		/* строка не является числом */
		case READ_ERROR_SYNTAX:
			return "ожидается одно число X";
		/* после числа есть лишние символы */
		case READ_ERROR_TRAILING:
			return "лишние символы после числа (точка — разделитель)";
		/* получено nan, inf или переполнение */
		case READ_ERROR_NOT_FINITE:
			return "нечисловое или переполненное значение";
		/* X меньше -1: формула не определена */
		case READ_ERROR_DOMAIN:
			return "X вне области определения формулы (X < -1)";
		/* X больше 30: выход за диапазон датчика */
		case READ_ERROR_RANGE:
			return "X вне диапазона датчика [0; 30]";
		/* строка не помещается в буфер чтения */
		case READ_ERROR_TOO_LONG:
			return "слишком длинная строка";
		/* неизвестный код состояния */
		default:
			return "неизвестная ошибка";
	}
}
