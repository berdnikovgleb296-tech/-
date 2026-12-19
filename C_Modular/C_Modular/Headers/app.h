/*
* Автор: Бердников Глеб
*/
#ifndef APP_H
#define APP_H

/*
* Модуль app: типы настроек приложения, пункты меню и функции
* инициализации и сброса настроек.
*/

#include "calculations.h"
#include "dynamic_array.h"

#define DEFAULT_INPUT_PATH "data/valid_60.txt"

typedef enum {
	OUTPUT_BRIEF = 0,     /* краткий вывод: строка, X, Q, состояние */
	OUTPUT_DETAILED = 1   /* подробный вывод: + dQ и ветвь формулы */
} OutputMode;

typedef enum {
	ERRORS_SKIP = 0,      /* пропускать некорректные записи */
	ERRORS_STOP = 1       /* остановиться на первой ошибке */
} ErrorMode;

enum {
	MENU_EXIT = 0,             /* выход из программы */
	MENU_PROCESS_FILE = 1,     /* обработка входного файла */
	MENU_CHANGE_PATH = 2,      /* изменение пути к входному файлу */
	MENU_CHANGE_CONTROL = 3,   /* изменение параметров контроля */
	MENU_TOGGLE_OUTPUT = 4,    /* переключение режима вывода */
	MENU_TOGGLE_ERRORS = 5,    /* переключение режима ошибок */
	MENU_RESET = 6,            /* сброс настроек */
	MENU_STATISTICS = 7        /* расчёт статистики по Q[1..23] */
};

typedef struct {
	char input_path[MAX_PATH_LENGTH];              /* путь к входному файлу */
	ControlSettings control;                       /* параметры контроля */
	OutputMode output_mode;                        /* режим вывода измерений */
	ErrorMode error_mode;                          /* режим обработки ошибок */
	DoubleArray q_values;                          /* динамический массив накопленных Q[] */
} AppSettings;

/*
* Устанавливает настройки программы по умолчанию и инициализирует пустой
* динамический массив Q.
* ptr_settings - изменяемая структура настроек (предварительно освобождённая).
* Возвращаемое значение: нет. Побочный эффект: заполняет ptr_settings.
*/
void init_default_settings(AppSettings *ptr_settings);

/*
* Сбрасывает все настройки и освобождает динамический массив Q.
* ptr_settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: освобождает память q_values
* и перезаписывает ptr_settings значениями по умолчанию.
*/
void reset_settings(AppSettings *ptr_settings);

#endif
