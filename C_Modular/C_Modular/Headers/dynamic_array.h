/*
* Автор: Бердников Глеб
*/
#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

/*
* Модуль dynamic_array: универсальный динамический массив вещественных чисел
* (хранение накопленных значений Q, автоматическое расширение буфера) и
* функции обработки массива из лабораторной работы «Динамический массив».
*/

#include <stddef.h>

#define ARRAY_NOT_FOUND (-1L)

typedef struct {
	double *data;        /* указатель на динамический буфер */
	size_t size;         /* текущее число элементов */
	size_t capacity;     /* текущая вместимость буфера */
} DoubleArray;

/*
* Инициализирует динамический массив с заданной начальной вместимостью.
* ptr_array - указатель на структуру DoubleArray;
* initial_capacity - начальное число элементов (0 — буфер не выделяется).
* Возвращает 1 при успехе и 0 при ошибке выделения памяти или неверных аргументах.
*/
int double_array_init(DoubleArray *ptr_array, size_t initial_capacity);

/*
* Освобождает память динамического массива и обнуляет его поля.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: освобождает ptr_array->data.
*/
void double_array_destroy(DoubleArray *ptr_array);

/*
* Очищает динамический массив без освобождения буфера.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: устанавливает size = 0.
*/
void double_array_clear(DoubleArray *ptr_array);

/*
* Резервирует буфер не менее чем под required_capacity элементов.
* ptr_array - указатель на структуру DoubleArray;
* required_capacity - требуемая вместимость.
* Возвращает 1 при успехе и 0 при ошибке realloc или неверных аргументах.
*/
int double_array_reserve(DoubleArray *ptr_array, size_t required_capacity);

/*
* Добавляет значение в конец динамического массива, при необходимости
* увеличивая буфер (амортизированная сложность O(1)).
* ptr_array - указатель на структуру DoubleArray; value - добавляемое значение.
* Возвращает 1 при успехе и 0 при ошибке выделения памяти.
*/
int double_array_push(DoubleArray *ptr_array, double value);

/*
* Возвращает текущее число элементов динамического массива.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает ptr_array->size или 0 для NULL.
*/
size_t double_array_size(const DoubleArray *ptr_array);

/*
* Возвращает указатель на изменяемый буфер динамического массива.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает ptr_array->data или NULL.
*/
double *double_array_data(DoubleArray *ptr_array);

/*
* Возвращает указатель на буфер динамического массива только для чтения.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает ptr_array->data или NULL.
*/
const double *double_array_const_data(const DoubleArray *ptr_array);

/*
* Вычисляет сумму элементов массива от ptr_begin до ptr_end включительно.
* ptr_begin, ptr_end - указатели на первый и последний элементы диапазона.
* Возвращает сумму; при неверных указателях возвращает 0.0.
*/
double sum_elements(const double *ptr_begin, const double *ptr_end);

/*
* Ищет элемент, равный заданному значению.
* ptr_array - указатель на массив; n - число элементов; element - искомое значение.
* Возвращает индекс первого найденного элемента или -1, если элемент не найден.
*/
long find_element(const double *ptr_array, size_t n, double element);

/*
* Удаляет элемент с заданным индексом со сдвигом оставшихся элементов влево.
* ptr_array - указатель на массив; ptr_ptr_size - указатель на число элементов;
* index - индекс удаляемого элемента.
* Возвращает 1 при успехе и 0, если индекс вне диапазона или аргументы NULL.
* Побочный эффект: изменяет массив и значение *ptr_size.
*/
int delete_element(double *ptr_array, size_t *ptr_size, size_t index);

#endif
