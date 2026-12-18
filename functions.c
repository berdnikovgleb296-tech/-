#include "functions.h"

ControlSettings default_control_settings(void)
{
    ControlSettings settings;

    settings.q_nominal = Q_NOMINAL_DEFAULT;
    settings.dq_limit = DQ_LIMIT_DEFAULT;
    settings.x_normal_min = X_NORMAL_MIN_DEFAULT;
    settings.x_normal_max = X_NORMAL_MAX_DEFAULT;
    return settings;
}

int validate_control_settings(const ControlSettings *settings)
{
    (void)settings;
    return 1;
}

double calc_q(double x)
{
    (void)x;
    return 0.0;
}

ControlState check_state(double x, double q, const ControlSettings *settings)
{
    (void)x;
    (void)q;
    (void)settings;
    return STATE_NORMAL;
}

const char *state_name(ControlState state)
{
    switch (state) {
        case STATE_NORMAL:
            return "НОРМА";
        case STATE_WARNING:
            return "ПРЕДУПРЕЖДЕНИЕ";
        case STATE_ALARM:
            return "ТРЕВОГА";
        default:
            return "НЕИЗВЕСТНО";
    }
}

const char *q_branch_name(double x)
{
    (void)x;
    return "?";
}

int parse_number(const char *text, double *value)
{
    (void)text;
    (void)value;
    return 0;
}

ReadStatus read_next_measurement(FILE *stream, double *x, int *line_number)
{
    (void)stream;
    (void)x;
    (void)line_number;
    return READ_EOF;
}

const char *read_status_reason(ReadStatus status)
{
    (void)status;
    return "заглушка";
}

int calculate_statistics(const double *q_values, int count, Statistics *stats)
{
    (void)q_values;
    (void)count;
    (void)stats;
    return 0;
}
