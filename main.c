#include "functions.h"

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
    char input_path[MAX_PATH_LENGTH];
    ControlSettings control;
    OutputMode output_mode;
    ErrorMode error_mode;
} AppSettings;

enum {
    MENU_EXIT = 0,
    MENU_PROCESS_FILE = 1,
    MENU_CHANGE_PATH = 2,
    MENU_CHANGE_CONTROL = 3,
    MENU_TOGGLE_OUTPUT = 4,
    MENU_TOGGLE_ERRORS = 5,
    MENU_RESET = 6
};

static int input_eof = 0;

static void configure_console(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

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

static void init_default_settings(AppSettings *settings)
{
    strcpy(settings->input_path, DEFAULT_INPUT_PATH);
    settings->control = default_control_settings();
    settings->output_mode = OUTPUT_DETAILED;
    settings->error_mode = ERRORS_SKIP;
}

static void print_welcome(void)
{
    puts("============================================================");
    puts("  Мониторинг технологического процесса (вариант 18)");
    puts("  Содержание примеси X: диапазон 0..30 %, штатный режим 0..8 %");
    puts("  Номинальный индикатор Q0 = 50.00; сигнал при |Q - Q0| > 10");
    puts("============================================================");
}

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
}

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
    puts("  0 - выход");
}

static void print_usage(const char *program_name)
{
    printf("Использование:\n");
    printf("  %s                  — интерактивный режим (меню)\n", program_name);
    printf("  %s <файл>           — обработать файл с настройками по умолчанию\n", program_name);
    printf("  %s --help           — показать эту справку\n", program_name);
    puts("");
    puts("Формат входного файла: одно число X (содержание примеси, %) в строке.");
    puts("Пустые строки и строки, начинающиеся с #, пропускаются.");
    puts("Десятичный разделитель — точка. Допустимый X: от -1 до 30.");
}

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

static int process_file(const AppSettings *settings)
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
    if (processed != MEASUREMENTS_NOMINAL) {
        printf("Примечание: обработано %d из %d измерений, предусмотренных вариантом.\n",
               processed, MEASUREMENTS_NOMINAL);
    }
    return (errors > 0 || processed == 0) ? 1 : 0;
}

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

static void toggle_output_mode(AppSettings *settings)
{
    settings->output_mode = (settings->output_mode == OUTPUT_DETAILED)
                                ? OUTPUT_BRIEF
                                : OUTPUT_DETAILED;
    printf("Режим вывода: %s.\n",
           settings->output_mode == OUTPUT_DETAILED ? "подробный" : "краткий");
}

static void toggle_error_mode(AppSettings *settings)
{
    settings->error_mode = (settings->error_mode == ERRORS_SKIP)
                               ? ERRORS_STOP
                               : ERRORS_SKIP;
    printf("Режим обработки ошибок: %s.\n",
           settings->error_mode == ERRORS_STOP ? "остановиться на первой ошибке"
                                               : "пропускать некорректные записи");
}

static void reset_settings(AppSettings *settings)
{
    init_default_settings(settings);
    puts("Настройки сброшены на значения по умолчанию.");
}

int main(int argc, char *argv[])
{
    AppSettings settings;
    char line[LINE_BUFFER_SIZE];
    int running = 1;
    int choice = 0;

    configure_console();
    init_default_settings(&settings);

    if (argc > 1) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        if (argc == 2 && argv[1][0] != '-') {
            if (strlen(argv[1]) >= MAX_PATH_LENGTH) {
                puts("Ошибка: слишком длинный путь к файлу.");
                return 2;
            }
            strcpy(settings.input_path, argv[1]);
            return process_file(&settings);
        }
        print_usage(argv[0]);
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
    return 0;
}
