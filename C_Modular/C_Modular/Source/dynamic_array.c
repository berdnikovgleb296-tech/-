/*
* Автор: Бердников Глеб
*/
/*
* Реализация модуля dynamic_array: динамический массив вещественных чисел
* (malloc/realloc/free) и функции обработки массива по лабораторной работе 17.
*/

#include "dynamic_array.h"

#include <stdlib.h>

/*
* Инициализирует динамический массив с заданной начальной вместимостью.
* array - указатель на структуру DoubleArray;
* initial_capacity - начальное число элементов (0 — буфер не выделяется).
* Возвращает 1 при успехе и 0 при ошибке выделения памяти или неверных аргументах.
*/
int double_array_init(DoubleArray *array, size_t initial_capacity)
{
    if (array == NULL) {
        return 0;
    }
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;

    if (initial_capacity == 0) {
        return 1;
    }
    if (initial_capacity > ((size_t)-1) / sizeof(double)) {
        return 0;
    }
    array->data = (double *)malloc(initial_capacity * sizeof(double));
    if (array->data == NULL) {
        return 0;
    }
    array->capacity = initial_capacity;
    return 1;
}

/*
* Освобождает память динамического массива и обнуляет его поля.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: освобождает array->data.
*/
void double_array_destroy(DoubleArray *array)
{
    if (array == NULL) {
        return;
    }
    free(array->data);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
}

/*
* Очищает динамический массив без освобождения буфера.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: устанавливает size = 0.
*/
void double_array_clear(DoubleArray *array)
{
    if (array != NULL) {
        array->size = 0;
    }
}

/*
* Резервирует буфер не менее чем под required_capacity элементов.
* array - указатель на структуру DoubleArray;
* required_capacity - требуемая вместимость.
* Возвращает 1 при успехе и 0 при ошибке realloc или неверных аргументах.
*/
int double_array_reserve(DoubleArray *array, size_t required_capacity)
{
    size_t new_capacity = 0;
    double *new_data = NULL;

    if (array == NULL) {
        return 0;
    }
    if (required_capacity <= array->capacity) {
        return 1;
    }
    if (required_capacity > ((size_t)-1) / sizeof(double)) {
        return 0;
    }

    new_capacity = (array->capacity == 0) ? 4 : array->capacity;
    while (new_capacity < required_capacity) {
        if (new_capacity > ((size_t)-1) / 2) {
            new_capacity = required_capacity;
            break;
        }
        new_capacity *= 2;
    }
    if (new_capacity > ((size_t)-1) / sizeof(double)) {
        new_capacity = required_capacity;
    }

    new_data = (double *)realloc(array->data, new_capacity * sizeof(double));
    if (new_data == NULL) {
        return 0;
    }
    array->data = new_data;
    array->capacity = new_capacity;
    return 1;
}

/*
* Добавляет значение в конец динамического массива, при необходимости
* увеличивая буфер (амортизированная сложность O(1)).
* array - указатель на структуру DoubleArray; value - добавляемое значение.
* Возвращает 1 при успехе и 0 при ошибке выделения памяти.
*/
int double_array_push(DoubleArray *array, double value)
{
    if (array == NULL) {
        return 0;
    }
    if (array->size == array->capacity) {
        if (!double_array_reserve(array, array->size + 1)) {
            return 0;
        }
    }
    array->data[array->size] = value;
    array->size++;
    return 1;
}

/*
* Возвращает текущее число элементов динамического массива.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает array->size или 0 для NULL.
*/
size_t double_array_size(const DoubleArray *array)
{
    return (array == NULL) ? 0 : array->size;
}

/*
* Возвращает указатель на изменяемый буфер динамического массива.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает array->data или NULL.
*/
double *double_array_data(DoubleArray *array)
{
    return (array == NULL) ? NULL : array->data;
}

/*
* Возвращает указатель на буфер динамического массива только для чтения.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает array->data или NULL.
*/
const double *double_array_const_data(const DoubleArray *array)
{
    return (array == NULL) ? NULL : array->data;
}

/*
* Вычисляет сумму элементов массива от begin до end включительно.
* begin, end - указатели на первый и последний элементы диапазона.
* Возвращает сумму; при неверных указателях возвращает 0.0.
*/
double sum_elements(const double *begin, const double *end)
{
    const double *pointer = NULL;
    double sum = 0.0;

    if (begin == NULL || end == NULL || begin > end) {
        return 0.0;
    }
    pointer = begin;
    for (;;) {
        sum += *pointer;
        if (pointer == end) {
            break;
        }
        pointer++;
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
        return -1L;
    }
    for (i = 0; i < n; i++) {
        if (ptr_array[i] == element) {
            return (long)i;
        }
    }
    return -1L;
}

/*
* Удаляет элемент с заданным индексом со сдвигом оставшихся элементов влево.
* ptr_array - указатель на массив; size - указатель на число элементов;
* index - индекс удаляемого элемента.
* Возвращает 1 при успехе и 0, если индекс вне диапазона или аргументы NULL.
* Побочный эффект: изменяет массив и значение *size.
*/
int delete_element(double *ptr_array, size_t *size, size_t index)
{
    size_t i = 0;

    if (ptr_array == NULL || size == NULL || *size == 0 || index >= *size) {
        return 0;
    }
    for (i = index; i + 1 < *size; i++) {
        ptr_array[i] = ptr_array[i + 1];
    }
    (*size)--;
    return 1;
}
