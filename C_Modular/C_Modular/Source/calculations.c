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

static void trim_in_place(char *text);
static int has_number_syntax(const char *text);
static ReadStatus parse_measurement_text(const char *text, double *value);

/*
* Удаляет ведущие и замыкающие пробельные символы из строки.
* text - изменяемая строка; результат записывается в ту же память.
* Возвращаемое значение: нет. Побочный эффект: изменяет строку text.
*/
static void trim_in_place(char *text)
{
    char *start = text;
    size_t length = 0;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

/*
* Проверяет, что строка полностью соответствует записи десятичного числа.
* text - проверяемая строка без пробелов по краям.
* Возвращает 1 для чисел вида [+-]цифры[.цифры][e[+-]цифры] и 0 иначе.
*/
static int has_number_syntax(const char *text)
{
    int digits = 0;

    if (*text == '+' || *text == '-') {
        text++;
    }
    while (isdigit((unsigned char)*text)) {
        digits++;
        text++;
    }
    if (*text == '.') {
        text++;
        while (isdigit((unsigned char)*text)) {
            digits++;
            text++;
        }
    }
    if (digits == 0) {
        return 0;
    }
    if (*text == 'e' || *text == 'E') {
        text++;
        if (*text == '+' || *text == '-') {
            text++;
        }
        if (!isdigit((unsigned char)*text)) {
            return 0;
        }
        while (isdigit((unsigned char)*text)) {
            text++;
        }
    }
    return *text == '\0';
}

/*
* Разбирает строку записи измерения и проверяет значение X.
* text - строка из файла без пробелов по краям;
* value - указатель для записи разобранного числа.
* Возвращает READ_OK, READ_ERROR_SYNTAX, READ_ERROR_TRAILING,
* READ_ERROR_NOT_FINITE, READ_ERROR_DOMAIN или READ_ERROR_RANGE.
*/
static ReadStatus parse_measurement_text(const char *text, double *value)
{
    char buffer[LINE_BUFFER_SIZE];
    char *end = NULL;
    char *tail = NULL;
    double parsed = 0.0;

    if (strlen(text) >= sizeof(buffer)) {
        return READ_ERROR_TOO_LONG;
    }
    strcpy(buffer, text);
    trim_in_place(buffer);
    if (buffer[0] == '\0') {
        return READ_ERROR_SYNTAX;
    }

    errno = 0;
    parsed = strtod(buffer, &end);
    if (end == buffer) {
        return READ_ERROR_SYNTAX;
    }

    tail = end;
    while (*tail != '\0' && isspace((unsigned char)*tail)) {
        tail++;
    }
    if (*tail != '\0') {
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

    *value = parsed;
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
    ControlSettings settings;

    settings.q_nominal = Q_NOMINAL_DEFAULT;
    settings.dq_limit = DQ_LIMIT_DEFAULT;
    settings.x_normal_min = X_NORMAL_MIN_DEFAULT;
    settings.x_normal_max = X_NORMAL_MAX_DEFAULT;
    return settings;
}

/*
* Проверяет согласованность параметров контроля.
* settings - указатель на проверяемую структуру ControlSettings.
* Возвращает 1, если параметры конечны, порог неотрицателен, границы
* упорядочены и входят в область [-1; 30], и 0 в противном случае.
*/
int validate_control_settings(const ControlSettings *settings)
{
    if (settings == NULL) {
        return 0;
    }
    if (!isfinite(settings->q_nominal) || !isfinite(settings->dq_limit) ||
        !isfinite(settings->x_normal_min) || !isfinite(settings->x_normal_max)) {
        return 0;
    }
    if (settings->dq_limit < 0.0) {
        return 0;
    }
    if (settings->x_normal_min >= settings->x_normal_max) {
        return 0;
    }
    if (settings->x_normal_min < X_DOMAIN_MIN || settings->x_normal_max > X_SENSOR_MAX) {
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
        return FORMULA_NEG_COEFF * sqrt(x + 1.0) + FORMULA_NEG_OFFSET;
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
* settings - параметры контроля.
* Возвращает STATE_ALARM при |Q-Q0| > порога, STATE_WARNING при выходе X
* за штатный диапазон и STATE_NORMAL в остальных случаях.
*/
ControlState check_state(double x, double q, const ControlSettings *settings)
{
    if (settings == NULL || !isfinite(x) || !isfinite(q)) {
        return STATE_ALARM;
    }
    if (fabs(q - settings->q_nominal) > settings->dq_limit) {
        return STATE_ALARM;
    }
    if (x < settings->x_normal_min || x > settings->x_normal_max) {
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
        case STATE_NORMAL:
            return "НОРМА";
        case STATE_WARNING:
            return "ПРЕДУПРЕЖДЕНИЕ";
        case STATE_ALARM:
            return "ТРЕВОГА";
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
* text - строка для разбора; value - указатель для записи результата.
* Возвращает 1 при успехе и 0, если строка не является числом или не помещается в буфер.
*/
int parse_number(const char *text, double *value)
{
    char buffer[LINE_BUFFER_SIZE];
    char *end = NULL;
    double parsed = 0.0;

    if (text == NULL || value == NULL || strlen(text) >= sizeof(buffer)) {
        return 0;
    }
    strcpy(buffer, text);
    trim_in_place(buffer);
    if (buffer[0] == '\0' || !has_number_syntax(buffer)) {
        return 0;
    }

    errno = 0;
    parsed = strtod(buffer, &end);
    if (end == buffer || *end != '\0' || !isfinite(parsed)) {
        return 0;
    }
    *value = parsed;
    return 1;
}

/*
* Последовательно читает из файла очередное корректное показание X.
* Пустые строки и строки с комментарием # пропускаются.
* stream - открытый входной поток;
* x - указатель для записи значения X;
* line_number - счётчик прочитанных строк (увеличивается для каждой строки файла).
* Возвращает READ_OK, READ_EOF или код ошибки READ_ERROR_*.
* Побочный эффект: изменяет позицию чтения в stream и значение *line_number.
*/
ReadStatus read_next_measurement(FILE *stream, double *x, int *line_number)
{
    char line[LINE_BUFFER_SIZE];
    char *text = NULL;
    ReadStatus status = READ_OK;
    int has_newline = 0;
    int ch = 0;

    if (stream == NULL || x == NULL || line_number == NULL) {
        return READ_EOF;
    }

    while (fgets(line, sizeof(line), stream) != NULL) {
        (*line_number)++;
        has_newline = strchr(line, '\n') != NULL;
        if (!has_newline && !feof(stream)) {
            while ((ch = fgetc(stream)) != '\n' && ch != EOF) {
            }
            return READ_ERROR_TOO_LONG;
        }

        text = line;
        if (*line_number == 1 && (unsigned char)text[0] == 0xEF &&
            (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) {
            text += 3;
        }
        trim_in_place(text);
        if (text[0] == '\0' || text[0] == '#') {
            continue;
        }

        status = parse_measurement_text(text, x);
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
        case READ_OK:
            return "запись корректна";
        case READ_EOF:
            return "конец файла";
        case READ_ERROR_SYNTAX:
            return "ожидается одно число X";
        case READ_ERROR_TRAILING:
            return "лишние символы после числа (десятичный разделитель — точка)";
        case READ_ERROR_NOT_FINITE:
            return "нечисловое или переполненное значение";
        case READ_ERROR_DOMAIN:
            return "X вне области определения формулы (X < -1)";
        case READ_ERROR_RANGE:
            return "X вне диапазона датчика [0; 30]";
        case READ_ERROR_TOO_LONG:
            return "слишком длинная строка";
        default:
            return "неизвестная ошибка";
    }
}
