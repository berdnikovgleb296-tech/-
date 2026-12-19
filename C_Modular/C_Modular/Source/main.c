/*
* Автор: Бердников Глеб
*/
/*
* Главный модуль программы: приветствие, меню, настройки, режимы,
* потоковая обработка файла, накопление массива Q[] и вывод статистики.
*/

#include "calculations.h"
#include "dynamic_array.h"
#include "statistics.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define DEFAULT_INPUT_PATH "data/valid_60.txt"

typedef enum {
    OUTPUT_BRIEF = 0,
    OUTPUT_DETAILED = 1
} OutputMode;

typedef enum {
    ERRORS_SKIP = 0,
    ERRORS_STOP = 1
} ErrorMode;

typedef struct {
    char input_path[MAX_PATH_LENGTH];              /* путь к входному файлу */
    ControlSettings control;                       /* параметры контроля */
    OutputMode output_mode;                        /* режим вывода измерений */
    ErrorMode error_mode;                          /* режим обработки ошибок */
    DoubleArray q_values;                          /* динамический массив накопленных Q[] */
} AppSettings;

enum {
    MENU_EXIT = 0,
    MENU_PROCESS_FILE = 1,
    MENU_CHANGE_PATH = 2,
    MENU_CHANGE_CONTROL = 3,
    MENU_TOGGLE_OUTPUT = 4,
    MENU_TOGGLE_ERRORS = 5,
    MENU_RESET = 6,
    MENU_STATISTICS = 7
};

static int input_eof = 0;

static void configure_console(void);
static int read_line(char *buffer, size_t size);
static int is_blank_text(const char *text);
static int parse_menu_choice(const char *text, int *value);
static void init_default_settings(AppSettings *settings);
static void print_welcome(void);
static void print_settings(const AppSettings *settings);
static void print_menu(void);
static void print_usage(const char *program_name);
static void print_record_error(int line_number, ReadStatus status, double x,
                               ErrorMode error_mode);
static int process_file(AppSettings *settings);
static void prompt_change_path(AppSettings *settings);
static int prompt_double_value(const char *title, double current, double *result);
static void prompt_change_control(AppSettings *settings);
static void toggle_output_mode(AppSettings *settings);
static void toggle_error_mode(AppSettings *settings);
static void reset_settings(AppSettings *settings);
static void show_statistics(const AppSettings *settings);

/*
* Переводит консоль Windows в кодовую страницу UTF-8 для вывода русского текста.
* Параметры: нет.
* Возвращаемое значение: нет. Побочный эффект: меняет кодовую страницу консоли.
*/
static void configure_console(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

/*
* Читает одну строку со стандартного ввода и удаляет перевод строки.
* buffer - буфер для строки; size - размер буфера.
* Возвращает 1 при успехе и 0 при достижении конца ввода (EOF).
* Побочный эффект: устанавливает флаг input_eof при EOF.
*/
static int read_line(char *buffer, size_t size)
{
    size_t length = 0;
    int ch = 0;

    if (fgets(buffer, (int)size, stdin) == NULL) {
        input_eof = 1;
        return 0;
    }
    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[--length] = '\0';
    } else if (!feof(stdin)) {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    if (length > 0 && buffer[length - 1] == '\r') {
        buffer[--length] = '\0';
    }
    return 1;
}

/*
* Проверяет, состоит ли строка только из пробельных символов.
* text - проверяемая строка.
* Возвращает 1 для пустой или пробельной строки и 0 иначе.
*/
static int is_blank_text(const char *text)
{
    while (*text != '\0') {
        if (!isspace((unsigned char)*text)) {
            return 0;
        }
        text++;
    }
    return 1;
}

/*
* Разбирает номер пункта меню как целое число.
* text - строка с номером; value - указатель для записи результата.
* Возвращает 1 при успехе и 0 при некорректной записи или переполнении.
*/
static int parse_menu_choice(const char *text, int *value)
{
    char *end = NULL;
    long parsed = 0;

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (end == text || errno == ERANGE) {
        return 0;
    }
    while (*end != '\0' && isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
        return 0;
    }
    *value = (int)parsed;
    return 1;
}

/*
* Устанавливает настройки программы по умолчанию и инициализирует пустой
* динамический массив Q.
* settings - изменяемая структура настроек (предварительно освобождённая).
* Возвращаемое значение: нет. Побочный эффект: заполняет settings.
*/
static void init_default_settings(AppSettings *settings)
{
    strcpy(settings->input_path, DEFAULT_INPUT_PATH);
    settings->control = default_control_settings();
    settings->output_mode = OUTPUT_DETAILED;
    settings->error_mode = ERRORS_SKIP;
    (void)double_array_init(&settings->q_values, 0);
}

/*
* Выводит приветствие и назначение программы.
* Параметры: нет.
* Возвращаемое значение: нет.
*/
static void print_welcome(void)
{
    puts("============================================================");
    puts("  Мониторинг технологического процесса (вариант 18)");
    puts("  Содержание примеси X: диапазон 0..30 %, штатный режим 0..8 %");
    puts("  Номинальный индикатор Q0 = 50.00; сигнал при |Q - Q0| > 10");
    puts("  Статистика: динамический массив Q[], Q[1..23] — средний |прирост|, max и min");
    puts("============================================================");
}

/*
* Выводит текущие настройки и число накопленных значений Q.
* settings - текущие настройки программы.
* Возвращаемое значение: нет.
*/
static void print_settings(const AppSettings *settings)
{
    puts("");
    puts("Текущие настройки:");
    printf("  Входной файл: %s\n", settings->input_path);
    printf("  Q0 = %.2f; порог |Q - Q0| = %.2f; штатный диапазон X: [%.2f; %.2f] %%\n",
           settings->control.q_nominal, settings->control.dq_limit,
           settings->control.x_normal_min, settings->control.x_normal_max);
    printf("  Режим вывода: %s\n",
           settings->output_mode == OUTPUT_DETAILED ? "подробный" : "краткий");
    printf("  Режим ошибок: %s\n",
           settings->error_mode == ERRORS_STOP ? "остановиться на первой ошибке"
                                               : "пропускать некорректные записи");
    printf("  Накоплено значений Q: %d\n", (int)double_array_size(&settings->q_values));
}

/*
* Выводит главное меню программы.
* Параметры: нет.
* Возвращаемое значение: нет.
*/
static void print_menu(void)
{
    puts("");
    puts("Меню:");
    puts("  1 - обработать файл");
    puts("  2 - изменить путь к входному файлу");
    puts("  3 - изменить параметры контроля (Q0, порог, границы нормы)");
    puts("  4 - переключить режим вывода (краткий/подробный)");
    puts("  5 - переключить режим обработки ошибок");
    puts("  6 - сбросить настройки по умолчанию");
    puts("  7 - рассчитать статистику по накопленным Q[1..23]");
    puts("  0 - выход");
}

/*
* Выводит справку по использованию программы и формату файла.
* program_name - имя исполняемого файла из argv[0].
* Возвращаемое значение: нет.
*/
static void print_usage(const char *program_name)
{
    printf("Использование:\n");
    printf("  %s                  — интерактивный режим (меню)\n", program_name);
    printf("  %s <файл>           — обработать файл и вывести статистику\n", program_name);
    printf("  %s --help           — показать эту справку\n", program_name);
    puts("");
    puts("Формат входного файла: одно число X (содержание примеси, %) в строке.");
    puts("Пустые строки и строки, начинающиеся с #, пропускаются.");
    puts("Десятичный разделитель — точка. Допустимый X: от -1 до 30.");
}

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
    const char *tail = (error_mode == ERRORS_STOP) ? "Обработка остановлена."
                                                    : "Запись пропущена.";

    if (status == READ_ERROR_DOMAIN || status == READ_ERROR_RANGE) {
        printf("Строка %d: X = %.2f — %s. %s\n", line_number, x,
               read_status_reason(status), tail);
    } else {
        printf("Строка %d: %s. %s\n", line_number, read_status_reason(status), tail);
    }
}

/*
* Обрабатывает входной файл: читает записи, рассчитывает Q, выполняет контроль,
* выводит состояние для каждого измерения и накапливает Q[] в динамическом
* массиве DoubleArray (буфер расширяется по мере поступления данных).
* settings - настройки программы; после обработки заполняется settings->q_values.
* Возвращает 0 при успешной обработке без ошибок и 1 при ошибке файла,
* пустом файле или наличии некорректных записей.
*/
static int process_file(AppSettings *settings)
{
    FILE *file = NULL;
    char line_header_printed = 0;
    double x = 0.0;
    double q = 0.0;
    double dq = 0.0;
    int line_number = 0;
    int processed = 0;
    int errors = 0;
    int state_counts[3] = {0, 0, 0};
    ReadStatus status = READ_OK;
    ControlState state = STATE_NORMAL;

    file = fopen(settings->input_path, "r");
    if (file == NULL) {
        printf("Ошибка: не удалось открыть файл \"%s\".\n", settings->input_path);
        return 1;
    }
    double_array_clear(&settings->q_values);

    printf("\nОбработка файла: %s\n", settings->input_path);
    if (settings->output_mode == OUTPUT_DETAILED) {
        puts("Стр.|   X, %  |      Q    |    dQ     | Ветвь формулы | Состояние");
        puts("----+---------+-----------+-----------+---------------+----------------------");
        line_header_printed = 1;
    }

    while ((status = read_next_measurement(file, &x, &line_number)) != READ_EOF) {
        if (status != READ_OK) {
            errors++;
            print_record_error(line_number, status, x, settings->error_mode);
            if (settings->error_mode == ERRORS_STOP) {
                break;
            }
            continue;
        }

        q = calc_q(x);
        if (!isfinite(q)) {
            errors++;
            printf("Строка %d: не удалось вычислить Q для X = %.2f. %s\n",
                   line_number, x,
                   settings->error_mode == ERRORS_STOP ? "Обработка остановлена."
                                                       : "Запись пропущена.");
            if (settings->error_mode == ERRORS_STOP) {
                break;
            }
            continue;
        }

        state = check_state(x, q, &settings->control);
        state_counts[(int)state]++;
        processed++;
        if (!double_array_push(&settings->q_values, q)) {
            errors++;
            printf("Строка %d: не удалось сохранить Q в динамическом массиве (нет памяти). %s\n",
                   line_number,
                   settings->error_mode == ERRORS_STOP ? "Обработка остановлена."
                                                       : "Запись пропущена.");
            if (settings->error_mode == ERRORS_STOP) {
                break;
            }
            continue;
        }
        dq = fabs(q - settings->control.q_nominal);

        if (settings->output_mode == OUTPUT_DETAILED) {
            printf("%3d | %7.2f | %9.4f | %9.4f | %-13s | %s\n",
                   line_number, x, q, dq, q_branch_name(x), state_name(state));
        } else {
            printf("%3d | X = %7.2f %% | Q = %9.4f | %s\n",
                   line_number, x, q, state_name(state));
        }
    }

    fclose(file);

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
    printf("Накоплено значений Q: %d.\n", (int)double_array_size(&settings->q_values));
    if (processed != MEASUREMENTS_NOMINAL) {
        printf("Примечание: обработано %d из %d измерений, предусмотренных вариантом.\n",
               processed, MEASUREMENTS_NOMINAL);
    }
    puts("Для расчёта статистики выберите пункт 7 меню.");
    return (errors > 0 || processed == 0) ? 1 : 0;
}

/*
* Запрашивает новый путь к входному файлу и сохраняет его в настройках.
* settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: меняет settings->input_path.
*/
static void prompt_change_path(AppSettings *settings)
{
    char line[LINE_BUFFER_SIZE];

    printf("Текущий путь: %s\n", settings->input_path);
    printf("Новый путь (Enter — оставить без изменений): ");
    if (!read_line(line, sizeof(line))) {
        return;
    }
    if (is_blank_text(line)) {
        puts("Путь не изменён.");
        return;
    }
    if (strlen(line) >= MAX_PATH_LENGTH) {
        puts("Ошибка: слишком длинный путь. Путь не изменён.");
        return;
    }
    strcpy(settings->input_path, line);
    printf("Новый путь: %s\n", settings->input_path);
}

/*
* Запрашивает у пользователя числовое значение с возможностью оставить текущее.
* title - подпись параметра; current - текущее значение;
* result - указатель для записи введённого значения.
* Возвращает 1 при успешном вводе (или пустом вводе) и 0 при ошибке/EOF.
*/
static int prompt_double_value(const char *title, double current, double *result)
{
    char line[LINE_BUFFER_SIZE];
    double value = 0.0;

    printf("  %s [%.2f]: ", title, current);
    if (!read_line(line, sizeof(line))) {
        return 0;
    }
    if (is_blank_text(line)) {
        *result = current;
        return 1;
    }
    if (!parse_number(line, &value)) {
        printf("Ошибка: \"%s\" — некорректное число.\n", line);
        return 0;
    }
    *result = value;
    return 1;
}

/*
* Запрашивает и применяет новые параметры контроля с проверкой согласованности.
* settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: при успехе меняет settings->control.
*/
static void prompt_change_control(AppSettings *settings)
{
    ControlSettings candidate = settings->control;
    double value = 0.0;

    puts("Введите новые параметры контроля (Enter — оставить прежнее значение):");
    if (!prompt_double_value("Номинал Q0", candidate.q_nominal, &value)) {
        if (!input_eof) {
            puts("Изменения отменены.");
        }
        return;
    }
    candidate.q_nominal = value;

    if (!prompt_double_value("Порог |Q - Q0|", candidate.dq_limit, &value)) {
        if (!input_eof) {
            puts("Изменения отменены.");
        }
        return;
    }
    candidate.dq_limit = value;

    if (!prompt_double_value("Нижняя граница штатного режима X", candidate.x_normal_min, &value)) {
        if (!input_eof) {
            puts("Изменения отменены.");
        }
        return;
    }
    candidate.x_normal_min = value;

    if (!prompt_double_value("Верхняя граница штатного режима X", candidate.x_normal_max, &value)) {
        if (!input_eof) {
            puts("Изменения отменены.");
        }
        return;
    }
    candidate.x_normal_max = value;

    if (!validate_control_settings(&candidate)) {
        puts("Ошибка: параметры не согласованы (порог < 0, границы нормы не входят");
        puts("в область определения или нижняя граница не меньше верхней).");
        puts("Изменения отменены.");
        return;
    }
    settings->control = candidate;
    puts("Параметры контроля обновлены.");
}

/*
* Переключает режим вывода измерений между подробным и кратким.
* settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: меняет settings->output_mode.
*/
static void toggle_output_mode(AppSettings *settings)
{
    settings->output_mode = (settings->output_mode == OUTPUT_DETAILED)
                                ? OUTPUT_BRIEF
                                : OUTPUT_DETAILED;
    printf("Режим вывода: %s.\n",
           settings->output_mode == OUTPUT_DETAILED ? "подробный" : "краткий");
}

/*
* Переключает режим обработки ошибок: пропускать записи или остановиться.
* settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: меняет settings->error_mode.
*/
static void toggle_error_mode(AppSettings *settings)
{
    settings->error_mode = (settings->error_mode == ERRORS_SKIP)
                               ? ERRORS_STOP
                               : ERRORS_SKIP;
    printf("Режим обработки ошибок: %s.\n",
           settings->error_mode == ERRORS_STOP ? "остановиться на первой ошибке"
                                               : "пропускать некорректные записи");
}

/*
* Сбрасывает все настройки и освобождает динамический массив Q.
* settings - изменяемая структура настроек.
* Возвращаемое значение: нет. Побочный эффект: освобождает память q_values
* и перезаписывает settings значениями по умолчанию.
*/
static void reset_settings(AppSettings *settings)
{
    double_array_destroy(&settings->q_values);
    init_default_settings(settings);
    puts("Настройки сброшены на значения по умолчанию, динамический массив Q очищен.");
}

/*
* Выводит статистические характеристики динамического массива Q по варианту 18.
* Данные берутся через double_array_const_data/double_array_size, расчёт выполняет
* модуль statistics. Для расчёта используется интервал Q[1..23] (или меньше,
* если накоплено меньше значений). Корректно обрабатывает пустой массив и
* единственное значение. Дополнительно выводит сумму Q[1..n] функцией sum_elements.
* settings - настройки с динамическим массивом q_values.
* Возвращаемое значение: нет.
*/
static void show_statistics(const AppSettings *settings)
{
    const DoubleArray *q_array = &settings->q_values;
    const double *values = double_array_const_data(q_array);
    int available = (int)double_array_size(q_array);
    int analyzed = available;
    Statistics stats;

    puts("");
    if (available == 0 || values == NULL) {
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
               values[0]);
        puts("не определены, статистика не рассчитывается.");
        return;
    }
    if (!calculate_statistics(q_array, &stats)) {
        puts("Ошибка: недостаточно данных для расчёта статистики.");
        return;
    }

    printf("Число приростов (Q[i+1] - Q[i]): %d\n", (int)stats.increments_count);
    printf("Средний абсолютный прирост: %.4f\n", stats.average_abs_increment);
    printf("Максимальный прирост: %.4f\n", stats.max_increment);
    printf("Минимальный прирост: %.4f\n", stats.min_increment);
    printf("Среднее арифметическое Q[1] и Q[%d]: %.4f\n",
           analyzed, average_two(values[0], values[analyzed - 1]));
    printf("Сумма Q[1..%d] (sum_elements): %.4f\n",
           analyzed, sum_elements(values, values + analyzed - 1));
    if (available > STATS_INTERVAL_LENGTH) {
        puts("Примечание: по варианту 18 используются только первые 23 значения Q.");
    }
}

/*
* Точка входа в программу: выбирает режим командной строки или интерактивное меню.
* argc, argv - параметры командной строки.
* Возвращает код завершения: 0 — успех, 1 — ошибка файла/данных, 2 — неверные аргументы.
*/
int main(int argc, char *argv[])
{
    AppSettings settings;
    char line[LINE_BUFFER_SIZE];
    int running = 1;
    int choice = 0;
    int result = 0;

    configure_console();
    init_default_settings(&settings);

    if (argc > 1) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            print_usage(argv[0]);
            double_array_destroy(&settings.q_values);
            return 0;
        }
        if (argc == 2 && argv[1][0] != '-') {
            if (strlen(argv[1]) >= MAX_PATH_LENGTH) {
                puts("Ошибка: слишком длинный путь к файлу.");
                double_array_destroy(&settings.q_values);
                return 2;
            }
            strcpy(settings.input_path, argv[1]);
            result = process_file(&settings);
            show_statistics(&settings);
            double_array_destroy(&settings.q_values);
            return result;
        }
        print_usage(argv[0]);
        double_array_destroy(&settings.q_values);
        return 2;
    }

    print_welcome();
    while (running) {
        print_settings(&settings);
        print_menu();
        printf("Выбор: ");
        if (!read_line(line, sizeof(line))) {
            puts("\nВвод завершён (EOF). Выход.");
            break;
        }
        if (!parse_menu_choice(line, &choice)) {
            puts("Неверный ввод. Введите номер пункта меню.");
            continue;
        }

        switch (choice) {
            case MENU_PROCESS_FILE:
                (void)process_file(&settings);
                break;
            case MENU_CHANGE_PATH:
                prompt_change_path(&settings);
                break;
            case MENU_CHANGE_CONTROL:
                prompt_change_control(&settings);
                break;
            case MENU_TOGGLE_OUTPUT:
                toggle_output_mode(&settings);
                break;
            case MENU_TOGGLE_ERRORS:
                toggle_error_mode(&settings);
                break;
            case MENU_RESET:
                reset_settings(&settings);
                break;
            case MENU_STATISTICS:
                show_statistics(&settings);
                break;
            case MENU_EXIT:
                puts("Работа программы завершена.");
                running = 0;
                break;
            default:
                puts("Неверный ввод. Введите номер пункта меню.");
                break;
        }

        if (input_eof) {
            puts("\nВвод завершён (EOF). Выход.");
            break;
        }
    }
    double_array_destroy(&settings.q_values);
    return 0;
}
