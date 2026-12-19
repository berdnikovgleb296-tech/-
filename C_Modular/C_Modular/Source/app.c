/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля app: инициализация настроек по умолчанию и сброс
* настроек с освобождением динамического массива Q.
*/

#include "app.h"

#include <stdio.h>
#include <string.h>

/*
* Устанавливает настройки программы по умолчанию и инициализирует пустой
* динамический массив Q.
* ptr_settings - изменяемая структура настроек (предварительно освобождённая).
* Возвращаемое значение: нет. Побочный эффект: заполняет ptr_settings.
*/
void init_default_settings(AppSettings *ptr_settings)
{
	strcpy(ptr_settings->input_path, DEFAULT_INPUT_PATH);
	ptr_settings->control = default_control_settings();
	ptr_settings->output_mode = OUTPUT_DETAILED;
	ptr_settings->error_mode = ERRORS_SKIP;
	(void)double_array_init(&ptr_settings->q_values, 0);
}

/*
* Сбрасывает все настройки и освобождает динамический массив Q.
* ptr_settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: освобождает память q_values
* и перезаписывает ptr_settings значениями по умолчанию.
*/
void reset_settings(AppSettings *ptr_settings)
{
	double_array_destroy(&ptr_settings->q_values);
	init_default_settings(ptr_settings);
	puts("Настройки сброшены на значения по умолчанию, динамический массив Q очищен.");
}
