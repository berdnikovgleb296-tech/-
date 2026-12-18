#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stddef.h>
#include <stdio.h>

#define PROJECT_VARIANT 18
#define MEASUREMENTS_NOMINAL 60

#define Q_NOMINAL_DEFAULT 50.0
#define DQ_LIMIT_DEFAULT 10.0
#define X_NORMAL_MIN_DEFAULT 0.0
#define X_NORMAL_MAX_DEFAULT 8.0

#define X_SENSOR_MIN 0.0
#define X_SENSOR_MAX 30.0
#define X_DOMAIN_MIN (-1.0)

#define X_BREAK_NEGATIVE 0.0
#define X_BREAK_LINEAR 8.0

#define FORMULA_NEG_COEFF 6.0
#define FORMULA_NEG_OFFSET 5.0
#define FORMULA_LINEAR_SLOPE 2.0
#define FORMULA_LINEAR_CENTER 4.0
#define FORMULA_LINEAR_OFFSET 50.0
#define FORMULA_QUAD_COEFF 0.25
#define FORMULA_QUAD_OFFSET 55.0

#define LINE_BUFFER_SIZE 256
#define MAX_PATH_LENGTH 260

typedef enum {
    STATE_NORMAL = 0,
    STATE_WARNING = 1,
    STATE_ALARM = 2
} ControlState;

typedef enum {
    READ_OK = 0,
    READ_EOF = 1,
    READ_ERROR_SYNTAX = 2,
    READ_ERROR_TRAILING = 3,
    READ_ERROR_NOT_FINITE = 4,
    READ_ERROR_DOMAIN = 5,
    READ_ERROR_RANGE = 6,
    READ_ERROR_TOO_LONG = 7
} ReadStatus;

typedef struct {
    double q_nominal;
    double dq_limit;
    double x_normal_min;
    double x_normal_max;
} ControlSettings;

typedef struct {
    double average_abs_increment;
    double max_increment;
    double min_increment;
    int count;
} Statistics;

ControlSettings default_control_settings(void);
int validate_control_settings(const ControlSettings *settings);

double calc_q(double x);
ControlState check_state(double x, double q, const ControlSettings *settings);
const char *state_name(ControlState state);
const char *q_branch_name(double x);

int parse_number(const char *text, double *value);
ReadStatus read_next_measurement(FILE *stream, double *x, int *line_number);
const char *read_status_reason(ReadStatus status);

int calculate_statistics(const double *q_values, int count, Statistics *stats);

#endif
