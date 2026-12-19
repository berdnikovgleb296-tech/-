/*
* Автор: Бердников Глеб
*/
#ifndef STATISTICS_H
#define STATISTICS_H

/*
* Модуль statistics: статистические характеристики накопленного массива Q
* по варианту 18 (интервал Q[1..23]) и вспомогательные функции.
*/

#define STATS_INTERVAL_LENGTH 23

typedef struct {
    double average_abs_increment; /* средний абсолютный прирост |Q[i+1] - Q[i]| */
    double max_increment;         /* максимальный прирост Q[i+1] - Q[i] */
    double min_increment;         /* минимальный прирост Q[i+1] - Q[i] */
    int count;                    /* число проанализированных значений Q */
    int increments_count;         /* число приростов (count - 1) */
} Statistics;

/*
* Вычисляет среднее арифметическое двух чисел.
* a, b - исходные числа.
* Возвращает (a + b) / 2.
*/
double average_two(double a, double b);

/*
* Вычисляет средний абсолютный прирост между соседними значениями Q.
* q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает сумму |Q[i+1] - Q[i]|, делённую на (count - 1); при count < 2 возвращает NAN.
*/
double average_abs_increment(const double *q_values, int count);

/*
* Находит максимальный прирост между соседними значениями Q.
* q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает максимум разностей Q[i+1] - Q[i]; при count < 2 возвращает NAN.
*/
double max_increment(const double *q_values, int count);

/*
* Находит минимальный прирост между соседними значениями Q.
* q_values - массив значений Q; count - число используемых значений (не менее 2).
* Возвращает минимум разностей Q[i+1] - Q[i]; при count < 2 возвращает NAN.
*/
double min_increment(const double *q_values, int count);

/*
* Рассчитывает полный набор статистических характеристик для Q[1..23].
* q_values - массив накопленных значений Q; count - число накопленных значений;
* stats - указатель на структуру Statistics для записи результата.
* Использует не более STATS_INTERVAL_LENGTH (23) первых значений.
* Возвращает 1 при успешном расчёте и 0, если данных меньше двух или указатели NULL.
*/
int calculate_statistics(const double *q_values, int count, Statistics *stats);

#endif
