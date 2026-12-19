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

typedef struct {
    double *data;        /* указатель на динамический буфер */
    size_t size;         /* текущее число элементов */
    size_t capacity;     /* текущая вместимость буфера */
} DoubleArray;

/*
* Инициализирует динамический массив с заданной начальной вместимостью.
* array - указатель на структуру DoubleArray;
* initial_capacity - начальное число элементов (0 — буфер не выделяется).
* Возвращает 1 при успехе и 0 при ошибке выделения памяти или неверных аргументах.
*/
int double_array_init(DoubleArray *array, size_t initial_capacity);

/*
* Освобождает память динамического массива и обнуляет его поля.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: освобождает array->data.
*/
void double_array_destroy(DoubleArray *array);

/*
* Очищает динамический массив без освобождения буфера.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращаемое значение: нет. Побочный эффект: устанавливает size = 0.
*/
void double_array_clear(DoubleArray *array);

/*
* Резервирует буфер не менее чем под required_capacity элементов.
* array - указатель на структуру DoubleArray;
* required_capacity - требуемая вместимость.
* Возвращает 1 при успехе и 0 при ошибке realloc или неверных аргументах.
*/
int double_array_reserve(DoubleArray *array, size_t required_capacity);

/*
* Добавляет значение в конец динамического массива, при необходимости
* увеличивая буфер (амортизированная сложность O(1)).
* array - указатель на структуру DoubleArray; value - добавляемое значение.
* Возвращает 1 при успехе и 0 при ошибке выделения памяти.
*/
int double_array_push(DoubleArray *array, double value);

/*
* Возвращает текущее число элементов динамического массива.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает array->size или 0 для NULL.
*/
size_t double_array_size(const DoubleArray *array);

/*
* Возвращает указатель на изменяемый буфер динамического массива.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает array->data или NULL.
*/
double *double_array_data(DoubleArray *array);

/*
* Возвращает указатель на буфер динамического массива только для чтения.
* array - указатель на структуру DoubleArray (может быть NULL).
* Возвращает array->data или NULL.
*/
const double *double_array_const_data(const DoubleArray *array);

/*
* Вычисляет сумму элементов массива от begin до end включительно.
* begin, end - указатели на первый и последний элементы диапазона.
* Возвращает сумму; при неверных указателях возвращает 0.0.
*/
double sum_elements(const double *begin, const double *end);

/*
* Ищет элемент, равный заданному значению.
* ptr_array - указатель на массив; n - число элементов; element - искомое значение.
* Возвращает индекс первого найденного элемента или -1, если элемент не найден.
*/
long find_element(const double *ptr_array, size_t n, double element);

/*
* Удаляет элемент с заданным индексом со сдвигом оставшихся элементов влево.
* ptr_array - указатель на массив; size - указатель на число элементов;
* index - индекс удаляемого элемента.
* Возвращает 1 при успехе и 0, если индекс вне диапазона или аргументы NULL.
* Побочный эффект: изменяет массив и значение *size.
*/
int delete_element(double *ptr_array, size_t *size, size_t index);

#endif
