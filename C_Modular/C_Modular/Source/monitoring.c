/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля monitoring: чтение файла, расчёт Q и контроль в потоковом
* режиме, накопление Q[] в DoubleArray, вывод статистики по Q[1..23].
*/

#include "monitoring.h"
#include "calculations.h"
#include "dynamic_array.h"
#include "statistics.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void print_record_error(int line_number, ReadStatus status, double x,
							   ErrorMode error_mode);

/*
* Выводит сообщение об ошибке чтения записи файла.
* line_number - номер строки файла; status - код ошибки;
* x - разобранное значение X (для ошибок области определения и диапазона);
* error_mode - режим обработки ошибок для выбора завершающей фразы.
* Возвращаемое значение: нет.
*/
static void print_record_error(int line_number, ReadStatus status, double x,
							   ErrorMode error_mode)
{
	const char *ptr_tail = (error_mode == ERRORS_STOP) ? "Обработка остановлена."
													: "Запись пропущена.";

	if (status == READ_ERROR_DOMAIN || status == READ_ERROR_RANGE) {
		printf("Строка %d: X = %.2f — %s. %s\n", line_number, x,
			   read_status_reason(status), ptr_tail);
	} else {
		printf("Строка %d: %s. %s\n", line_number, read_status_reason(status), ptr_tail);
	}
}

/*
* Обрабатывает входной файл: читает записи, рассчитывает Q, выполняет контроль,
* выводит состояние для каждого измерения и накапливает Q[] в динамическом
* массиве DoubleArray (буфер расширяется по мере поступления данных).
* ptr_settings - настройки программы; после обработки заполняется ptr_settings->q_values.
* Возвращает 0 при успешной обработке без ошибок и 1 при ошибке файла,
* пустом файле или наличии некорректных записей.
*/
int process_file(AppSettings *ptr_settings)
{
	FILE *ptr_file = NULL;
	char line_header_printed = 0;
	double x = 0.0;
	double q = 0.0;
	double dq = 0.0;
	int line_number = 0;
	int processed = 0;
	int errors = 0;
	int state_counts[CONTROL_STATE_COUNT] = {0};
	ReadStatus status = READ_OK;
	ControlState state = STATE_NORMAL;

	ptr_file = fopen(ptr_settings->input_path, "r");
	if (ptr_file == NULL) {
		printf("Ошибка: не удалось открыть файл \"%s\".\n", ptr_settings->input_path);
		return 1;
	}
	double_array_clear(&ptr_settings->q_values);

	printf("\nОбработка файла: %s\n", ptr_settings->input_path);
	if (ptr_settings->output_mode == OUTPUT_DETAILED) {
		puts("Стр.|   X, %  |      Q    |    dQ     | Ветвь формулы | Состояние");
		puts("----+---------+-----------+-----------+---------------+----------------------");
		line_header_printed = 1;
	}

	while ((status = read_next_measurement(ptr_file, &x, &line_number)) != READ_EOF) {
		if (status != READ_OK) {
			errors++;
			print_record_error(line_number, status, x, ptr_settings->error_mode);
			if (ptr_settings->error_mode == ERRORS_STOP) {
				break;
			}
			continue;
		}

		q = calc_q(x);
		if (!isfinite(q)) {
			errors++;
			printf("Строка %d: не удалось вычислить Q для X = %.2f. %s\n",
				   line_number, x,
				   ptr_settings->error_mode == ERRORS_STOP ? "Обработка остановлена."
													   : "Запись пропущена.");
			if (ptr_settings->error_mode == ERRORS_STOP) {
				break;
			}
			continue;
		}

		state = check_state(x, q, &ptr_settings->control);
		state_counts[(int)state]++;
		processed++;
		if (!double_array_push(&ptr_settings->q_values, q)) {
			errors++;
			printf("Строка %d: не удалось сохранить Q в динамическом массиве (нет памяти). %s\n",
				   line_number,
				   ptr_settings->error_mode == ERRORS_STOP ? "Обработка остановлена."
													   : "Запись пропущена.");
			if (ptr_settings->error_mode == ERRORS_STOP) {
				break;
			}
			continue;
		}
		dq = fabs(q - ptr_settings->control.q_nominal);

		if (ptr_settings->output_mode == OUTPUT_DETAILED) {
			printf("%3d | %7.2f | %9.4f | %9.4f | %-13s | %s\n",
				   line_number, x, q, dq, q_branch_name(x), state_name(state));
		} else {
			printf("%3d | X = %7.2f %% | Q = %9.4f | %s\n",
				   line_number, x, q, state_name(state));
		}
	}

	fclose(ptr_file);

	if (!line_header_printed) {
		puts("");
	}
	if (processed == 0 && errors == 0) {
		puts("Файл пуст: измерений для обработки нет.");
	}
	puts("------------------------------------------------------------");
	printf("Просмотрено строк: %d; обработано измерений: %d; ошибок: %d.\n",
		   line_number, processed, errors);
	printf("Состояния: НОРМА — %d; ПРЕДУПРЕЖДЕНИЕ — %d; ТРЕВОГА — %d.\n",
		   state_counts[STATE_NORMAL], state_counts[STATE_WARNING],
		   state_counts[STATE_ALARM]);
	printf("Накоплено значений Q: %d.\n", (int)double_array_size(&ptr_settings->q_values));
	if (processed != MEASUREMENTS_NOMINAL) {
		printf("Примечание: обработано %d из %d измерений, предусмотренных вариантом.\n",
			   processed, MEASUREMENTS_NOMINAL);
	}
	puts("Для расчёта статистики выберите пункт 7 меню.");
	return (errors > 0 || processed == 0) ? 1 : 0;
}

/*
* Выводит статистические характеристики динамического массива Q по варианту 18.
* Данные берутся через double_array_const_data/double_array_size, расчёт выполняет
* модуль statistics. Для расчёта используется интервал Q[1..23] (или меньше,
* если накоплено меньше значений). Корректно обрабатывает пустой массив и
* единственное значение. Дополнительно выводит сумму Q[1..n] функцией sum_elements.
* ptr_settings - настройки с динамическим массивом q_values.
* Возвращаемое значение: нет.
*/
void show_statistics(const AppSettings *ptr_settings)
{
	const DoubleArray *ptr_q_array = &ptr_settings->q_values;
	const double *ptr_values = double_array_const_data(ptr_q_array);
	int available = (int)double_array_size(ptr_q_array);
	int analyzed = available;
	Statistics stats;

	puts("");
	if (available == 0 || ptr_values == NULL) {
		puts("Статистический анализ: динамический массив накопленных Q пуст.");
		puts("Сначала обработайте файл (пункт 1), затем повторите расчёт статистики.");
		return;
	}
	if (analyzed > STATS_INTERVAL_LENGTH) {
		analyzed = STATS_INTERVAL_LENGTH;
	}

	puts("Статистический анализ накопленных значений Q (вариант 18)");
	printf("Накоплено значений Q: %d; анализируется интервал Q[1..%d].\n",
		   available, analyzed);

	if (analyzed == 1) {
		printf("Одно значение Q[1] = %.4f: приросты между соседними значениями\n",
			   ptr_values[0]);
		puts("не определены, статистика не рассчитывается.");
		return;
	}
	if (!calculate_statistics(ptr_q_array, &stats)) {
		puts("Ошибка: недостаточно данных для расчёта статистики.");
		return;
	}

	printf("Число приростов (Q[i+1] - Q[i]): %d\n", (int)stats.increments_count);
	printf("Средний абсолютный прирост: %.4f\n", stats.average_abs_increment);
	printf("Максимальный прирост: %.4f\n", stats.max_increment);
	printf("Минимальный прирост: %.4f\n", stats.min_increment);
	printf("Среднее арифметическое Q[1] и Q[%d]: %.4f\n",
		   analyzed, average_two(ptr_values[0], ptr_values[analyzed - 1]));
	printf("Сумма Q[1..%d] (sum_elements): %.4f\n",
		   analyzed, sum_elements(ptr_values, ptr_values + analyzed - 1));
	if (available > STATS_INTERVAL_LENGTH) {
		puts("Примечание: по варианту 18 используются только первые 23 значения Q.");
	}
}
