#include "functions.h"

#include <math.h>
#include <stdio.h>

static void print_welcome(void)
{
    puts("============================================================");
    puts("  Мониторинг технологического процесса (вариант 18)");
    puts("  Этап КТ2: расчёт индикатора Q и базовый контроль");
    puts("============================================================");
}

static void print_test_results(void)
{
    const double test_values[] = {
        -1.0, -0.5, 0.0, 4.0, 8.0, 9.0, 10.0, 12.47, 12.48, 30.0
    };
    ControlSettings settings = default_control_settings();
    int count = (int)(sizeof(test_values) / sizeof(test_values[0]));
    int i = 0;

    puts("");
    puts("Тестовые значения (X — показание, Q — индикатор, dQ = |Q - Q0|):");
    puts("  № |   X, %  |      Q    |    dQ     | Ветвь формулы | Состояние");
    puts("----+---------+-----------+-----------+---------------+----------------------");
    for (i = 0; i < count; i++) {
        double x = test_values[i];
        double q = calc_q(x);
        double dq = fabs(q - settings.q_nominal);
        ControlState state = check_state(x, q, &settings);

        printf("%3d | %7.2f | %9.4f | %9.4f | %-13s | %s\n",
               i + 1, x, q, dq, q_branch_name(x), state_name(state));
    }
    printf("\nQ0 = %.2f; порог |Q - Q0| = %.2f.\n",
           settings.q_nominal, settings.dq_limit);
}

int main(void)
{
    print_welcome();
    print_test_results();
    return 0;
}
