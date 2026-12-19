/*
* Автор: Бердников Глеб
*/
#ifndef STATISTICS_H
#define STATISTICS_H

/*
* Модуль statistics: статистические характеристики накопленного массива Q
* по варианту 18 (интервал Q[1..23]) и вспомогательные функции.
* Модуль работает с динамическим массивом DoubleArray из модуля dynamic_array.
*/

#include "dynamic_array.h"

#include <stddef.h>

#define STATS_INTERVAL_LENGTH 23
#define STATS_MIN_COUNT 2

typedef struct {
	double average_abs_increment; /* средний абсолютный прирост |Q[i+1] - Q[i]| */
	double max_increment;         /* максимальный прирост Q[i+1] - Q[i] */
	double min_increment;         /* минимальный прирост Q[i+1] - Q[i] */
	size_t count;                 /* число проанализированных значений Q */
	size_t increments_count;      /* число приростов (count - 1) */
} Statistics;

/*
* Вычисляет среднее арифметическое двух чисел.
* first, second - исходные числа.
* Возвращает (first + second) / 2.
*/
double average_two(double first, double second);

/*
* Вычисляет средний абсолютный прирост между соседними значениями Q.
* ptr_q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает сумму |Q[i+1] - Q[i]|, делённую на (count - 1); при count < 2 возвращает NAN.
*/
double average_abs_increment(const double *ptr_q_values, size_t count);

/*
* Находит максимальный прирост между соседними значениями Q.
* ptr_q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает максимум разностей Q[i+1] - Q[i]; при count < 2 возвращает NAN.
*/
double max_increment(const double *ptr_q_values, size_t count);

/*
* Находит минимальный прирост между соседними значениями Q.
* ptr_q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает минимум разностей Q[i+1] - Q[i]; при count < 2 возвращает NAN.
*/
double min_increment(const double *ptr_q_values, size_t count);

/*
* Рассчитывает полный набор статистических характеристик для Q[1..23].
* ptr_array - динамический массив накопленных значений Q;
* ptr_stats - указатель на структуру Statistics для записи результата.
* Использует не более STATS_INTERVAL_LENGTH (23) первых элементов массива.
* Побочный эффект: массив не изменяется.
* Возвращает 1 при успешном расчёте и 0, если элементов меньше двух или указатели NULL.
*/
int calculate_statistics(const DoubleArray *ptr_array, Statistics *ptr_stats);

#endif
