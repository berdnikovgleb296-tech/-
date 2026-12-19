/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля statistics: отдельные функции для среднего абсолютного
* прироста, максимального и минимального прироста, а также среднего двух чисел.
*/

#include "statistics.h"

#include <math.h>
#include <stddef.h>

/*
* Вычисляет среднее арифметическое двух чисел.
* a, b - исходные числа.
* Возвращает (a + b) / 2.
*/
double average_two(double a, double b)
{
    return (a + b) / 2.0;
}

/*
* Вычисляет средний абсолютный прирост между соседними значениями Q.
* q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает сумму |Q[i+1] - Q[i]|, делённую на (count - 1); при count < 2 возвращает NAN.
*/
double average_abs_increment(const double *q_values, int count)
{
    double sum = 0.0;
    int i = 0;

    if (q_values == NULL || count < 2) {
        return NAN;
    }
    for (i = 0; i < count - 1; i++) {
        sum += fabs(q_values[i + 1] - q_values[i]);
    }
    return sum / (double)(count - 1);
}

/*
* Находит максимальный прирост между соседними значениями Q.
* q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает максимум разностей Q[i+1] - Q[i]; при count < 2 возвращает NAN.
*/
double max_increment(const double *q_values, int count)
{
    double max_value = 0.0;
    double delta = 0.0;
    int i = 0;

    if (q_values == NULL || count < 2) {
        return NAN;
    }
    max_value = q_values[1] - q_values[0];
    for (i = 1; i < count - 1; i++) {
        delta = q_values[i + 1] - q_values[i];
        if (delta > max_value) {
            max_value = delta;
        }
    }
    return max_value;
}

/*
* Находит минимальный прирост между соседними значениями Q.
* q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает минимум разностей Q[i+1] - Q[i]; при count < 2 возвращает NAN.
*/
double min_increment(const double *q_values, int count)
{
    double min_value = 0.0;
    double delta = 0.0;
    int i = 0;

    if (q_values == NULL || count < 2) {
        return NAN;
    }
    min_value = q_values[1] - q_values[0];
    for (i = 1; i < count - 1; i++) {
        delta = q_values[i + 1] - q_values[i];
        if (delta < min_value) {
            min_value = delta;
        }
    }
    return min_value;
}

/*
* Рассчитывает полный набор статистических характеристик для Q[1..23].
* q_values - массив накопленных значений Q; count - число накопленных значений;
* stats - указатель на структуру Statistics для записи результата.
* Использует не более STATS_INTERVAL_LENGTH (23) первых значений.
* Возвращает 1 при успешном расчёте и 0, если данных меньше двух или указатели NULL.
*/
int calculate_statistics(const double *q_values, int count, Statistics *stats)
{
    int used_count = count;

    if (q_values == NULL || stats == NULL || count < 2) {
        return 0;
    }
    if (used_count > STATS_INTERVAL_LENGTH) {
        used_count = STATS_INTERVAL_LENGTH;
    }
    stats->count = used_count;
    stats->increments_count = used_count - 1;
    stats->average_abs_increment = average_abs_increment(q_values, used_count);
    stats->max_increment = max_increment(q_values, used_count);
    stats->min_increment = min_increment(q_values, used_count);
    return 1;
}
