/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля interface: диалог с пользователем, меню, настройки,
* вывод приветствия, справки и параметров.
*/

#include "interface.h"
#include "calculations.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int input_eof = 0;

static int is_blank_text(const char *ptr_text);
static int prompt_double_value(const char *ptr_title, double current, double *ptr_result);

/*
* Возвращает 1, если при вводе был достигнут конец файла, и 0 иначе.
* Параметры: нет.
*/
int interface_input_eof(void)
{
	return input_eof;
}

/*
* Переводит консоль Windows в кодовую страницу UTF-8 для вывода русского текста.
* Параметры: нет.
* Возвращаемое значение: нет. Побочный эффект: вызывает системную команду chcp.
*/
void configure_console(void)
{
#ifdef _WIN32
	(void)system("chcp 65001 > nul");
#endif
}

/*
* Читает одну строку со стандартного ввода и удаляет перевод строки.
* ptr_buffer - буфер для строки; size - размер буфера.
* Возвращает 1 при успехе и 0 при достижении конца ввода (EOF).
* Побочный эффект: устанавливает флаг input_eof при EOF.
*/
int read_line(char *ptr_buffer, size_t size)
{
	size_t length = 0;
	int ch = 0;

	if (fgets(ptr_buffer, (int)size, stdin) == NULL) {
		input_eof = 1;
		return 0;
	}
	length = strlen(ptr_buffer);
	if (length > 0 && ptr_buffer[length - 1] == '\n') {
		ptr_buffer[--length] = '\0';
	} else if (!feof(stdin)) {
		while ((ch = getchar()) != '\n' && ch != EOF) {
		}
	}
	if (length > 0 && ptr_buffer[length - 1] == '\r') {
		ptr_buffer[--length] = '\0';
	}
	return 1;
}

/*
* Проверяет, состоит ли строка только из пробельных символов.
* ptr_text - проверяемая строка.
* Возвращает 1 для пустой или пробельной строки и 0 иначе.
*/
static int is_blank_text(const char *ptr_text)
{
	while (*ptr_text != '\0') {
		if (!isspace((unsigned char)*ptr_text)) {
			return 0;
		}
		ptr_text++;
	}
	return 1;
}

/*
* Разбирает номер пункта меню как целое число.
* ptr_text - строка с номером; ptr_value - указатель для записи результата.
* Возвращает 1 при успехе и 0 при некорректной записи или переполнении.
*/
int parse_menu_choice(const char *ptr_text, int *ptr_value)
{
	char *ptr_end = NULL;
	long parsed = 0;

	errno = 0;
	parsed = strtol(ptr_text, &ptr_end, 10);
	if (ptr_end == ptr_text || errno == ERANGE) {
		return 0;
	}
	while (*ptr_end != '\0' && isspace((unsigned char)*ptr_end)) {
		ptr_end++;
	}
	if (*ptr_end != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
		return 0;
	}
	*ptr_value = (int)parsed;
	return 1;
}

/*
* Выводит приветствие и назначение программы.
* Параметры: нет.
* Возвращаемое значение: нет.
*/
void print_welcome(void)
{
	puts("============================================================");
	puts("  Мониторинг технологического процесса (вариант 18)");
	puts("  Содержание примеси X: диапазон 0..30 %, штатный режим 0..8 %");
	puts("  Номинальный индикатор Q0 = 50.00; сигнал при |Q - Q0| > 10");
	puts("  Статистика: динамический массив Q[], Q[1..23] — средний |прирост|, max и min");
	puts("============================================================");
}

/*
* Выводит текущие настройки и число накопленных значений Q.
* ptr_settings - текущие настройки программы.
* Возвращаемое значение: нет.
*/
void print_settings(const AppSettings *ptr_settings)
{
	puts("");
	puts("Текущие настройки:");
	printf("  Входной файл: %s\n", ptr_settings->input_path);
	printf("  Q0 = %.2f; порог |Q - Q0| = %.2f; штатный диапазон X: [%.2f; %.2f] %%\n",
		   ptr_settings->control.q_nominal, ptr_settings->control.dq_limit,
		   ptr_settings->control.x_normal_min, ptr_settings->control.x_normal_max);
	printf("  Режим вывода: %s\n",
		   ptr_settings->output_mode == OUTPUT_DETAILED ? "подробный" : "краткий");
	printf("  Режим ошибок: %s\n",
		   ptr_settings->error_mode == ERRORS_STOP ? "остановиться на первой ошибке"
											   : "пропускать некорректные записи");
	printf("  Накоплено значений Q: %d\n", (int)double_array_size(&ptr_settings->q_values));
}

/*
* Выводит главное меню программы.
* Параметры: нет.
* Возвращаемое значение: нет.
*/
void print_menu(void)
{
	puts("");
	puts("Меню:");
	puts("  1 - обработать файл");
	puts("  2 - изменить путь к входному файлу");
	puts("  3 - изменить параметры контроля (Q0, порог, границы нормы)");
	puts("  4 - переключить режим вывода (краткий/подробный)");
	puts("  5 - переключить режим обработки ошибок");
	puts("  6 - сбросить настройки по умолчанию");
	puts("  7 - рассчитать статистику по накопленным Q[1..23]");
	puts("  0 - выход");
}

/*
* Выводит справку по использованию программы и формату файла.
* ptr_program_name - имя исполняемого файла из argv[0].
* Возвращаемое значение: нет.
*/
void print_usage(const char *ptr_program_name)
{
	printf("Использование:\n");
	printf("  %s                  — интерактивный режим (меню)\n", ptr_program_name);
	printf("  %s <файл>           — обработать файл и вывести статистику\n", ptr_program_name);
	printf("  %s --help           — показать эту справку\n", ptr_program_name);
	puts("");
	puts("Формат входного файла: одно число X (содержание примеси, %) в строке.");
	puts("Пустые строки и строки, начинающиеся с #, пропускаются.");
	puts("Десятичный разделитель — точка. Допустимый X: от -1 до 30.");
}

/*
* Запрашивает новый путь к входному файлу и сохраняет его в настройках.
* ptr_settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: меняет ptr_settings->input_path.
*/
void prompt_change_path(AppSettings *ptr_settings)
{
	char line[LINE_BUFFER_SIZE];

	printf("Текущий путь: %s\n", ptr_settings->input_path);
	printf("Новый путь (Enter — оставить без изменений): ");
	if (!read_line(line, sizeof(line))) {
		return;
	}
	if (is_blank_text(line)) {
		puts("Путь не изменён.");
		return;
	}
	if (strlen(line) >= MAX_PATH_LENGTH) {
		puts("Ошибка: слишком длинный путь. Путь не изменён.");
		return;
	}
	strcpy(ptr_settings->input_path, line);
	printf("Новый путь: %s\n", ptr_settings->input_path);
}

/*
* Запрашивает у пользователя числовое значение с возможностью оставить текущее.
* ptr_title - подпись параметра; current - текущее значение;
* ptr_result - указатель для записи введённого значения.
* Возвращает 1 при успешном вводе (или пустом вводе) и 0 при ошибке/EOF.
*/
static int prompt_double_value(const char *ptr_title, double current, double *ptr_result)
{
	char line[LINE_BUFFER_SIZE];
	double value = 0.0;

	printf("  %s [%.2f]: ", ptr_title, current);
	if (!read_line(line, sizeof(line))) {
		return 0;
	}
	if (is_blank_text(line)) {
		*ptr_result = current;
		return 1;
	}
	if (!parse_number(line, &value)) {
		printf("Ошибка: \"%s\" — некорректное число.\n", line);
		return 0;
	}
	*ptr_result = value;
	return 1;
}

/*
* Запрашивает и применяет новые параметры контроля с проверкой согласованности.
* ptr_settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: при успехе меняет ptr_settings->control.
*/
void prompt_change_control(AppSettings *ptr_settings)
{
	ControlSettings candidate = ptr_settings->control;
	double value = 0.0;

	puts("Введите новые параметры контроля (Enter — оставить прежнее значение):");
	if (!prompt_double_value("Номинал Q0", candidate.q_nominal, &value)) {
		if (!input_eof) {
			puts("Изменения отменены.");
		}
		return;
	}
	candidate.q_nominal = value;

	if (!prompt_double_value("Порог |Q - Q0|", candidate.dq_limit, &value)) {
		if (!input_eof) {
			puts("Изменения отменены.");
		}
		return;
	}
	candidate.dq_limit = value;

	if (!prompt_double_value("Нижняя граница штатного режима X", candidate.x_normal_min, &value)) {
		if (!input_eof) {
			puts("Изменения отменены.");
		}
		return;
	}
	candidate.x_normal_min = value;

	if (!prompt_double_value("Верхняя граница штатного режима X", candidate.x_normal_max, &value)) {
		if (!input_eof) {
			puts("Изменения отменены.");
		}
		return;
	}
	candidate.x_normal_max = value;

	if (!validate_control_settings(&candidate)) {
		puts("Ошибка: параметры не согласованы (порог < 0, границы нормы не входят");
		puts("в область определения или нижняя граница не меньше верхней).");
		puts("Изменения отменены.");
		return;
	}
	ptr_settings->control = candidate;
	puts("Параметры контроля обновлены.");
}

/*
* Переключает режим вывода измерений между подробным и кратким.
* ptr_settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: меняет ptr_settings->output_mode.
*/
void toggle_output_mode(AppSettings *ptr_settings)
{
	ptr_settings->output_mode = (ptr_settings->output_mode == OUTPUT_DETAILED)
								? OUTPUT_BRIEF
								: OUTPUT_DETAILED;
	printf("Режим вывода: %s.\n",
		   ptr_settings->output_mode == OUTPUT_DETAILED ? "подробный" : "краткий");
}

/*
* Переключает режим обработки ошибок: пропускать записи или остановиться.
* ptr_settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: меняет ptr_settings->error_mode.
*/
void toggle_error_mode(AppSettings *ptr_settings)
{
	ptr_settings->error_mode = (ptr_settings->error_mode == ERRORS_SKIP)
							   ? ERRORS_STOP
							   : ERRORS_SKIP;
	printf("Режим обработки ошибок: %s.\n",
		   ptr_settings->error_mode == ERRORS_STOP ? "остановиться на первой ошибке"
											   : "пропускать некорректные записи");
}
