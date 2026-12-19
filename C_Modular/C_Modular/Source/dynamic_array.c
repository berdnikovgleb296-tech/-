/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля dynamic_array: динамический массив вещественных чисел
* (malloc/realloc/free) и функции обработки массива по лабораторной работе 17.
*/

#include "dynamic_array.h"

#include <stdlib.h>

#define ARRAY_INITIAL_CAPACITY 4
#define ARRAY_GROWTH_FACTOR 2

/*
* Инициализирует динамический массив с заданной начальной вместимостью.
* ptr_array - указатель на структуру DoubleArray;
* initial_capacity - начальное число элементов (0 — буфер не выделяется).
* Возвращает 1 при успехе и 0 при ошибке выделения памяти или неверных аргументах.
*/
int double_array_init(DoubleArray *ptr_array, size_t initial_capacity)
{
	if (ptr_array == NULL) {
		return 0;
	}
	ptr_array->data = NULL;
	ptr_array->size = 0;
	ptr_array->capacity = 0;

	if (initial_capacity == 0) {
		return 1;
	}
	if (initial_capacity > ((size_t)-1) / sizeof(double)) {
		return 0;
	}
	ptr_array->data = (double *)malloc(initial_capacity * sizeof(double));
	if (ptr_array->data == NULL) {
		return 0;
	}
	ptr_array->capacity = initial_capacity;
	return 1;
}

/*
* Освобождает память динамического массива и обнуляет его поля.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: освобождает ptr_array->data.
*/
void double_array_destroy(DoubleArray *ptr_array)
{
	if (ptr_array == NULL) {
		return;
	}
	free(ptr_array->data);
	ptr_array->data = NULL;
	ptr_array->size = 0;
	ptr_array->capacity = 0;
}

/*
* Очищает динамический массив без освобождения буфера.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: устанавливает size = 0.
*/
void double_array_clear(DoubleArray *ptr_array)
{
	if (ptr_array != NULL) {
		ptr_array->size = 0;
	}
}

/*
* Резервирует буфер не менее чем под required_capacity элементов.
* ptr_array - указатель на структуру DoubleArray;
* required_capacity - требуемая вместимость.
* Возвращает 1 при успехе и 0 при ошибке realloc или неверных аргументах.
*/
int double_array_reserve(DoubleArray *ptr_array, size_t required_capacity)
{
	size_t new_capacity = 0;
	double *ptr_new_data = NULL;

	if (ptr_array == NULL) {
		return 0;
	}
	if (required_capacity <= ptr_array->capacity) {
		return 1;
	}
	if (required_capacity > ((size_t)-1) / sizeof(double)) {
		return 0;
	}

	new_capacity = (ptr_array->capacity == 0) ? ARRAY_INITIAL_CAPACITY : ptr_array->capacity;
	while (new_capacity < required_capacity) {
		if (new_capacity > ((size_t)-1) / ARRAY_GROWTH_FACTOR) {
			new_capacity = required_capacity;
			break;
		}
		new_capacity *= ARRAY_GROWTH_FACTOR;
	}
	if (new_capacity > ((size_t)-1) / sizeof(double)) {
		new_capacity = required_capacity;
	}

	ptr_new_data = (double *)realloc(ptr_array->data, new_capacity * sizeof(double));
	if (ptr_new_data == NULL) {
		return 0;
	}
	ptr_array->data = ptr_new_data;
	ptr_array->capacity = new_capacity;
	return 1;
}

/*
* Добавляет значение в конец динамического массива, при необходимости
* увеличивая буфер (амортизированная сложность O(1)).
* ptr_array - указатель на структуру DoubleArray; value - добавляемое значение.
* Возвращает 1 при успехе и 0 при ошибке выделения памяти.
*/
int double_array_push(DoubleArray *ptr_array, double value)
{
	if (ptr_array == NULL) {
		return 0;
	}
	if (ptr_array->size == ptr_array->capacity) {
		if (!double_array_reserve(ptr_array, ptr_array->size + 1)) {
			return 0;
		}
	}
	ptr_array->data[ptr_array->size] = value;
	ptr_array->size++;
	return 1;
}

/*
* Возвращает текущее число элементов динамического массива.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает ptr_array->size или 0 для NULL.
*/
size_t double_array_size(const DoubleArray *ptr_array)
{
	return (ptr_array == NULL) ? 0 : ptr_array->size;
}

/*
* Возвращает указатель на изменяемый буфер динамического массива.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает ptr_array->data или NULL.
*/
double *double_array_data(DoubleArray *ptr_array)
{
	return (ptr_array == NULL) ? NULL : ptr_array->data;
}

/*
* Возвращает указатель на буфер динамического массива только для чтения.
* ptr_array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает ptr_array->data или NULL.
*/
const double *double_array_const_data(const DoubleArray *ptr_array)
{
	return (ptr_array == NULL) ? NULL : ptr_array->data;
}

/*
* Вычисляет сумму элементов массива от ptr_begin до ptr_end включительно.
* ptr_begin, ptr_end - указатели на первый и последний элементы диапазона.
* Возвращает сумму; при неверных указателях возвращает 0.0.
*/
double sum_elements(const double *ptr_begin, const double *ptr_end)
{
	const double *ptr_current = NULL;
	double sum = 0.0;

	if (ptr_begin == NULL || ptr_end == NULL || ptr_begin > ptr_end) {
		return 0.0;
	}
	ptr_current = ptr_begin;
	for (;;) {
		sum += *ptr_current;
		if (ptr_current == ptr_end) {
			break;
		}
		ptr_current++;
	}
	return sum;
}

/*
* Ищет элемент, равный заданному значению.
* ptr_array - указатель на массив; n - число элементов; element - искомое значение.
* Возвращает индекс первого найденного элемента или -1, если элемент не найден.
*/
long find_element(const double *ptr_array, size_t n, double element)
{
	size_t i = 0;

	if (ptr_array == NULL) {
		return ARRAY_NOT_FOUND;
	}
	for (i = 0; i < n; i++) {
		if (ptr_array[i] == element) {
			return (long)i;
		}
	}
	return ARRAY_NOT_FOUND;
}

/*
* Удаляет элемент с заданным индексом со сдвигом оставшихся элементов влево.
* ptr_array - указатель на массив; ptr_size - указатель на число элементов;
* index - индекс удаляемого элемента.
* Возвращает 1 при успехе и 0, если индекс вне диапазона или аргументы NULL.
* Побочный эффект: изменяет массив и значение *ptr_size.
*/
int delete_element(double *ptr_array, size_t *ptr_size, size_t index)
{
	size_t i = 0;

	if (ptr_array == NULL || ptr_size == NULL || *ptr_size == 0 || index >= *ptr_size) {
		return 0;
	}
	for (i = index; i + 1 < *ptr_size; i++) {
		ptr_array[i] = ptr_array[i + 1];
	}
	(*ptr_size)--;
	return 1;
}
