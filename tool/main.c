#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#define MAX_PAREN_DEPTH 256
#define MAX_STATE_ITERATIONS 10000000U

typedef struct {
    bool runtime_is_w;
    bool program_is_w;
    bool direct_logic_run;
    bool this_run_counts_once;
    unsigned long long run_count;
    double left;
    double right;
    char arithmetic_operator;
    bool has_runtime_is_w;
    bool has_program_is_w;
    bool has_direct_logic_run;
    bool has_this_run_counts_once;
    bool has_run_count;
    bool has_left;
    bool has_right;
    bool has_arithmetic_operator;
    const char *calculation_values;
    bool has_calculation_values;
} LogicInputs;

typedef struct {
    double value;
    size_t index;
} IndexedCalculationValue;

typedef struct {
    const char *input;
    size_t length;
    size_t position;
    size_t parenthesis_depth;
    size_t error_position;
    const char *error_message;
    const LogicInputs *inputs;
} Parser;

static bool set_error(Parser *parser, const char *message)
{
    if (parser->error_message == NULL) {
        parser->error_message = message;
        parser->error_position = parser->position;
    }
    return false;
}

static void skip_whitespace(Parser *parser)
{
    while (parser->position < parser->length &&
           isspace((unsigned char)parser->input[parser->position])) {
        parser->position++;
    }
}

static bool consume_literal(Parser *parser, const char *literal)
{
    size_t length = strlen(literal);

    if (length > parser->length - parser->position ||
        memcmp(parser->input + parser->position, literal, length) != 0) {
        return false;
    }

    parser->position += length;
    return true;
}

static bool consume_character(Parser *parser, char character)
{
    skip_whitespace(parser);
    if (parser->position == parser->length ||
        parser->input[parser->position] != character) {
        return false;
    }

    parser->position++;
    return true;
}

static bool parse_expression(Parser *parser, bool evaluate, bool *value);

static bool parse_primary(Parser *parser, bool evaluate, bool *value)
{
    skip_whitespace(parser);

    if (parser->position < parser->length &&
        (isalpha((unsigned char)parser->input[parser->position]) ||
         parser->input[parser->position] == '_')) {
        size_t start = parser->position;
        while (parser->position < parser->length &&
               (isalnum((unsigned char)parser->input[parser->position]) ||
                parser->input[parser->position] == '_')) {
            parser->position++;
        }

        size_t identifier_length = parser->position - start;
        const char *identifier = parser->input + start;
        if (identifier_length == 4 &&
            memcmp(identifier, "true", identifier_length) == 0) {
            *value = evaluate;
            return true;
        }
        if (identifier_length == 5 &&
            memcmp(identifier, "false", identifier_length) == 0) {
            *value = false;
            return true;
        }
        if (identifier_length == sizeof("runtime_is_w") - 1 &&
            memcmp(identifier, "runtime_is_w", identifier_length) == 0) {
            if (!parser->inputs->has_runtime_is_w) {
                parser->position = start;
                return set_error(parser, "missing input value for 'runtime_is_w'");
            }
            *value = evaluate && parser->inputs->runtime_is_w;
            return true;
        }
        if (identifier_length == sizeof("program_is_w") - 1 &&
            memcmp(identifier, "program_is_w", identifier_length) == 0) {
            if (!parser->inputs->has_program_is_w) {
                parser->position = start;
                return set_error(parser, "missing input value for 'program_is_w'");
            }
            *value = evaluate && parser->inputs->program_is_w;
            return true;
        }
        if (identifier_length == sizeof("direct_logic_run") - 1 &&
            memcmp(identifier, "direct_logic_run", identifier_length) == 0) {
            if (!parser->inputs->has_direct_logic_run) {
                parser->position = start;
                return set_error(parser, "missing input value for 'direct_logic_run'");
            }
            *value = evaluate && parser->inputs->direct_logic_run;
            return true;
        }
        if (identifier_length == sizeof("this_run_counts_once") - 1 &&
            memcmp(identifier, "this_run_counts_once", identifier_length) == 0) {
            if (!parser->inputs->has_this_run_counts_once) {
                parser->position = start;
                return set_error(parser, "missing input value for 'this_run_counts_once'");
            }
            *value = evaluate && parser->inputs->this_run_counts_once;
            return true;
        }
        if (identifier_length == sizeof("run_count_is_six") - 1 &&
            memcmp(identifier, "run_count_is_six", identifier_length) == 0) {
            if (!parser->inputs->has_run_count) {
                parser->position = start;
                return set_error(parser, "missing input value for 'run_count'");
            }
            *value = evaluate && parser->inputs->run_count == 6;
            return true;
        }

        parser->position = start;
        return set_error(parser, "unknown identifier");
    }

    if (consume_character(parser, '(')) {
        if (parser->parenthesis_depth == MAX_PAREN_DEPTH) {
            return set_error(parser, "maximum parenthesis nesting exceeded");
        }

        parser->parenthesis_depth++;
        bool nested_value;
        bool parsed = parse_expression(parser, evaluate, &nested_value);
        if (parsed && !consume_character(parser, ')')) {
            parsed = set_error(parser, "expected ')'");
        }
        parser->parenthesis_depth--;

        if (!parsed) {
            return false;
        }
        *value = nested_value;
        return true;
    }

    return set_error(parser, "expected 'true', 'false', identifier, or '('");
}

static bool parse_unary(Parser *parser, bool evaluate, bool *value)
{
    size_t negation_count = 0;
    skip_whitespace(parser);
    while (parser->position < parser->length &&
           parser->input[parser->position] == '!') {
        parser->position++;
        negation_count++;
        skip_whitespace(parser);
    }

    if (!parse_primary(parser, evaluate, value)) {
        return false;
    }
    if (evaluate && negation_count % 2 != 0) {
        *value = !*value;
    }
    return true;
}

static bool parse_and(Parser *parser, bool evaluate, bool *value)
{
    if (!parse_unary(parser, evaluate, value)) {
        return false;
    }

    for (;;) {
        bool right;
        skip_whitespace(parser);
        if (!consume_literal(parser, "&&")) {
            return true;
        }

        bool evaluate_right = evaluate && *value;
        if (!parse_unary(parser, evaluate_right, &right)) {
            return false;
        }
        if (evaluate) {
            *value = *value && right;
        }
    }
}

static bool parse_or(Parser *parser, bool evaluate, bool *value)
{
    if (!parse_and(parser, evaluate, value)) {
        return false;
    }

    for (;;) {
        bool right;
        skip_whitespace(parser);
        if (!consume_literal(parser, "||")) {
            return true;
        }

        bool evaluate_right = evaluate && !*value;
        if (!parse_and(parser, evaluate_right, &right)) {
            return false;
        }
        if (evaluate) {
            *value = *value || right;
        }
    }
}

static bool parse_expression(Parser *parser, bool evaluate, bool *value)
{
    return parse_or(parser, evaluate, value);
}

static bool parse_arithmetic_expression(Parser *parser, double *value);

static bool parse_arithmetic_primary(Parser *parser, double *value)
{
    skip_whitespace(parser);

    if (consume_character(parser, '(')) {
        if (parser->parenthesis_depth == MAX_PAREN_DEPTH) {
            return set_error(parser, "maximum parenthesis nesting exceeded");
        }

        parser->parenthesis_depth++;
        bool parsed = parse_arithmetic_expression(parser, value);
        if (parsed && !consume_character(parser, ')')) {
            parsed = set_error(parser, "expected ')'");
        }
        parser->parenthesis_depth--;
        return parsed;
    }

    size_t start = parser->position;
    bool has_digits = false;
    while (parser->position < parser->length &&
           isdigit((unsigned char)parser->input[parser->position])) {
        parser->position++;
        has_digits = true;
    }
    if (parser->position < parser->length &&
        parser->input[parser->position] == '.') {
        parser->position++;
        while (parser->position < parser->length &&
               isdigit((unsigned char)parser->input[parser->position])) {
            parser->position++;
            has_digits = true;
        }
    }
    if (!has_digits) {
        parser->position = start;
        return set_error(parser, "expected a number or '('");
    }
    if (parser->position < parser->length &&
        (parser->input[parser->position] == 'e' ||
         parser->input[parser->position] == 'E')) {
        parser->position++;
        if (parser->position < parser->length &&
            (parser->input[parser->position] == '+' ||
             parser->input[parser->position] == '-')) {
            parser->position++;
        }
        size_t exponent_start = parser->position;
        while (parser->position < parser->length &&
               isdigit((unsigned char)parser->input[parser->position])) {
            parser->position++;
        }
        if (parser->position == exponent_start) {
            return set_error(parser, "expected exponent digits");
        }
    }

    char *end;
    errno = 0;
    double number = strtod(parser->input + start, &end);
    if ((size_t)(end - parser->input) != parser->position ||
        errno == ERANGE || !isfinite(number)) {
        return set_error(parser, "number is out of range");
    }
    *value = number;
    return true;
}

static bool parse_arithmetic_unary(Parser *parser, double *value)
{
    bool negative = false;
    skip_whitespace(parser);
    while (parser->position < parser->length &&
           (parser->input[parser->position] == '+' ||
            parser->input[parser->position] == '-')) {
        if (parser->input[parser->position] == '-') {
            negative = !negative;
        }
        parser->position++;
        skip_whitespace(parser);
    }

    if (!parse_arithmetic_primary(parser, value)) {
        return false;
    }
    if (negative) {
        *value = -*value;
    }
    return true;
}

static bool parse_arithmetic_product(Parser *parser, double *value)
{
    if (!parse_arithmetic_unary(parser, value)) {
        return false;
    }

    for (;;) {
        skip_whitespace(parser);
        if (parser->position == parser->length ||
            (parser->input[parser->position] != '*' &&
             parser->input[parser->position] != '/')) {
            return true;
        }

        char operation = parser->input[parser->position++];
        double right;
        if (!parse_arithmetic_unary(parser, &right)) {
            return false;
        }
        if (operation == '/' && right == 0.0) {
            return set_error(parser, "division by zero");
        }
        *value = operation == '*' ? *value * right : *value / right;
        if (!isfinite(*value)) {
            return set_error(parser, "arithmetic result is out of range");
        }
    }
}

static bool parse_arithmetic_expression(Parser *parser, double *value)
{
    if (!parse_arithmetic_product(parser, value)) {
        return false;
    }

    for (;;) {
        skip_whitespace(parser);
        if (parser->position == parser->length ||
            (parser->input[parser->position] != '+' &&
             parser->input[parser->position] != '-')) {
            return true;
        }

        char operation = parser->input[parser->position++];
        double right;
        if (!parse_arithmetic_product(parser, &right)) {
            return false;
        }
        *value = operation == '+' ? *value + right : *value - right;
        if (!isfinite(*value)) {
            return set_error(parser, "arithmetic result is out of range");
        }
    }
}

static bool expect_word(Parser *parser, const char *word)
{
    skip_whitespace(parser);
    if (!consume_literal(parser, word) ||
        (parser->position < parser->length &&
         !isspace((unsigned char)parser->input[parser->position]))) {
        return set_error(parser, "unexpected calculation directive");
    }
    return true;
}

static bool parse_data_calculation_header(Parser *parser,
                                          size_t *calculation_count)
{
    if (!expect_word(parser, "left") ||
        !expect_word(parser, "operator") ||
        !expect_word(parser, "right") ||
        !expect_word(parser, "calculate") ||
        !expect_word(parser, "left") ||
        !expect_word(parser, "operator") ||
        !expect_word(parser, "right") ||
        !expect_word(parser, "count")) {
        return false;
    }

    skip_whitespace(parser);
    size_t count_start = parser->position;
    while (parser->position < parser->length &&
           isdigit((unsigned char)parser->input[parser->position])) {
        parser->position++;
    }
    if (parser->position == count_start) {
        return set_error(parser, "count must be a positive integer");
    }

    errno = 0;
    char *end;
    unsigned long long parsed_count =
        strtoull(parser->input + count_start, &end, 10);
    if (errno == ERANGE ||
        (size_t)(end - parser->input) != parser->position ||
        parsed_count == 0 || parsed_count > (unsigned long long)SIZE_MAX) {
        return set_error(parser, "count must be a positive integer");
    }
    *calculation_count = (size_t)parsed_count;

    return expect_word(parser, "output") &&
           expect_word(parser, "result") &&
           expect_word(parser, "calculations");
}

static bool parse_deweight_logic(Parser *parser)
{
    static const char *const expected[] = {
        "calculation_values", "calculate", "stable_unique",
        "calculation_values", "count", "1", "output", "unique_values",
        "unique_count", "state", "direct_deduplication", "execution_mode",
        "=", "direct", "run_output", "=", "one_run", "run_process", "=",
        "deduplicate_calculation_values", "run_process_order", "=",
        "validate_input", "deduplicate", "emit_output",
        "calculation_value_source", "=", "input", "input_shape", "=",
        "ordered_sequence", "input_value_type", "=", "finite_number",
        "input_values_are", "=", "completed_calculation_results",
        "deduplication_key", "=", "calculation_value",
        "deduplication_method", "=", "stable_first_occurrence", "equality",
        "=", "exact_numeric_value", "zero_equality", "=",
        "positive_and_negative_zero_are_equal", "output_order", "=",
        "order_of_first_occurrence", "empty_input", "=", "valid_empty_result",
        "unique_count", "=", "number_of_unique_values", "history", "=",
        "disabled", "persistence", "=", "none", "deduplicate_across_runs",
        "=", "false", "invalid_input", "=",
        "report_error_without_success_output", "fields", "calculation_values",
        "unique_values", "unique_count", "status", "=",
        "implemented_in_C_logic_runner", "w_runtime", "=", "not_implemented"
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        if (!expect_word(parser, expected[i])) {
            return false;
        }
    }
    skip_whitespace(parser);
    if (parser->position != parser->length) {
        return set_error(parser, "unexpected trailing calculation directive");
    }
    return true;
}

static int compare_indexed_calculation_values(const void *left,
                                              const void *right)
{
    const IndexedCalculationValue *left_value = left;
    const IndexedCalculationValue *right_value = right;
    if (left_value->value < right_value->value) {
        return -1;
    }
    if (left_value->value > right_value->value) {
        return 1;
    }
    if (left_value->index < right_value->index) {
        return -1;
    }
    return left_value->index > right_value->index;
}

static bool run_deweight_logic(const char *path, const LogicInputs *inputs)
{
    if (!inputs->has_calculation_values) {
        fprintf(stderr, "%s: missing input value for 'calculation_values'\n",
                path);
        return false;
    }

    Parser value_parser = {
        .input = inputs->calculation_values,
        .length = strlen(inputs->calculation_values),
        .position = 0,
        .parenthesis_depth = 0,
        .error_position = 0,
        .error_message = NULL,
        .inputs = inputs,
    };
    double *values = NULL;
    size_t value_count = 0;
    size_t value_capacity = 0;
    skip_whitespace(&value_parser);
    while (value_parser.position < value_parser.length) {
        double value;
        if (!parse_arithmetic_unary(&value_parser, &value)) {
            fprintf(stderr, "%s: invalid calculation_values: %s at byte %zu\n",
                    path, value_parser.error_message,
                    value_parser.error_position);
            free(values);
            return false;
        }
        if (value_count == value_capacity) {
            size_t next_capacity = value_capacity == 0 ? 8 : value_capacity * 2;
            if (next_capacity < value_capacity ||
                next_capacity > SIZE_MAX / sizeof(*values)) {
                fprintf(stderr, "%s: too many calculation values\n", path);
                free(values);
                return false;
            }
            double *next_values =
                realloc(values, next_capacity * sizeof(*values));
            if (next_values == NULL) {
                fprintf(stderr, "%s: out of memory reading calculation values\n",
                        path);
                free(values);
                return false;
            }
            values = next_values;
            value_capacity = next_capacity;
        }
        values[value_count++] = value;

        skip_whitespace(&value_parser);
        if (value_parser.position == value_parser.length) {
            break;
        }
        if (value_parser.input[value_parser.position] != ',') {
            value_parser.error_position = value_parser.position;
            fprintf(stderr,
                    "%s: expected ',' between calculation values at byte %zu\n",
                    path, value_parser.error_position);
            free(values);
            return false;
        }
        value_parser.position++;
        skip_whitespace(&value_parser);
        if (value_parser.position == value_parser.length) {
            fprintf(stderr,
                    "%s: calculation_values must not end with ',' at byte %zu\n",
                    path, value_parser.position);
            free(values);
            return false;
        }
    }

    IndexedCalculationValue *sorted_values = NULL;
    bool *first_occurrences = NULL;
    if (value_count > 0) {
        if (value_count > SIZE_MAX / sizeof(*sorted_values) ||
            value_count > SIZE_MAX / sizeof(*first_occurrences)) {
            fprintf(stderr, "%s: too many calculation values\n", path);
            free(values);
            return false;
        }
        sorted_values = malloc(value_count * sizeof(*sorted_values));
        first_occurrences = calloc(value_count, sizeof(*first_occurrences));
        if (sorted_values == NULL || first_occurrences == NULL) {
            fprintf(stderr, "%s: out of memory deduplicating values\n", path);
            free(sorted_values);
            free(first_occurrences);
            free(values);
            return false;
        }
        for (size_t i = 0; i < value_count; i++) {
            sorted_values[i] = (IndexedCalculationValue){values[i], i};
        }
        qsort(sorted_values, value_count, sizeof(*sorted_values),
              compare_indexed_calculation_values);
    }

    size_t unique_count = 0;
    for (size_t i = 0; i < value_count;) {
        size_t next = i + 1;
        while (next < value_count &&
               sorted_values[next].value == sorted_values[i].value) {
            next++;
        }
        first_occurrences[sorted_values[i].index] = true;
        unique_count++;
        i = next;
    }

    bool success = printf("unique_values=[") >= 0;
    bool first_output = true;
    for (size_t i = 0; success && i < value_count; i++) {
        if (!first_occurrences[i]) {
            continue;
        }
        if ((!first_output && putchar(',') == EOF) ||
            printf("%.*g", DBL_DECIMAL_DIG, values[i]) < 0) {
            success = false;
            break;
        }
        first_output = false;
    }
    if (success &&
        printf("] unique_count=%zu\n", unique_count) < 0) {
        success = false;
    }
    if (!success) {
        perror("stdout");
    }
    free(sorted_values);
    free(first_occurrences);
    free(values);
    return success;
}

static bool consume_word(Parser *parser, const char **word, size_t *length)
{
    skip_whitespace(parser);
    size_t start = parser->position;
    while (parser->position < parser->length &&
           !isspace((unsigned char)parser->input[parser->position])) {
        parser->position++;
    }
    if (parser->position == start) {
        return set_error(parser, "expected a state value");
    }
    *word = parser->input + start;
    *length = parser->position - start;
    return true;
}

static bool parse_positive_count(Parser *parser, size_t *count)
{
    skip_whitespace(parser);
    size_t start = parser->position;
    while (parser->position < parser->length &&
           isdigit((unsigned char)parser->input[parser->position])) {
        parser->position++;
    }
    if (parser->position == start) {
        return set_error(parser, "count must be a positive integer");
    }

    errno = 0;
    char *end;
    unsigned long long parsed =
        strtoull(parser->input + start, &end, 10);
    if (errno == ERANGE ||
        (size_t)(end - parser->input) != parser->position ||
        parsed == 0 || parsed > (unsigned long long)SIZE_MAX) {
        return set_error(parser, "count must be a positive integer");
    }
    *count = (size_t)parsed;
    return true;
}

static bool parse_state_declaration(Parser *parser, const char **filename,
                                    size_t *filename_length,
                                    size_t *iterations, size_t *result_count,
                                    size_t *initial_count,
                                    bool *run_status_in_progress,
                                    bool *direct_resource_run,
                                    bool *count_refund_after_process)
{
    if (!expect_word(parser, "state") ||
        !expect_word(parser, "iterative_calculation") ||
        !expect_word(parser, "iteration_mode") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "repeat_same_inputs") ||
        !expect_word(parser, "iteration_count") ||
        !expect_word(parser, "=") ||
        !parse_positive_count(parser, iterations) ||
        !expect_word(parser, "state_value") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "calculation_result") ||
        !expect_word(parser, "input_states") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "left") ||
        !expect_word(parser, "right") ||
        !expect_word(parser, "output_states") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "calculation_result") ||
        !expect_word(parser, "run_result") ||
        !expect_word(parser, "process_state") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "contains_calculation_state") ||
        !expect_word(parser, "data_states") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "left") ||
        !expect_word(parser, "right") ||
        !expect_word(parser, "calculation_logic") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "arithmetic.logic") ||
        !expect_word(parser, "calculation_mode") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "direct") ||
        !expect_word(parser, "health_threshold") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "none") ||
        !expect_word(parser, "result_availability") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "may_fail") ||
        !expect_word(parser, "calculation_failure") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "report_error_preserve_calculation_state") ||
        !expect_word(parser, "calculation_state_update") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "only_after_success") ||
        !expect_word(parser, "data_state_update") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "at_run_start") ||
        !expect_word(parser, "fields") ||
        !expect_word(parser, "data_state_left") ||
        !expect_word(parser, "data_state_right") ||
        !expect_word(parser, "calculation_state_operator") ||
        !expect_word(parser, "calculation_state_result") ||
        !expect_word(parser, "process_state_result") ||
        !expect_word(parser, "results") ||
        !expect_word(parser, "calculations") ||
        !expect_word(parser, "count") ||
        !expect_word(parser, "iterations") ||
        !expect_word(parser, "results") ||
        !expect_word(parser, "=") ||
        !parse_positive_count(parser, result_count) ||
        !expect_word(parser, "initial_count") ||
        !expect_word(parser, "=") ||
        !parse_positive_count(parser, initial_count) ||
        !expect_word(parser, "count_initialization") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "persisted_value_else_initial") ||
        !expect_word(parser, "count_type") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "scalar_number") ||
        !expect_word(parser, "count_is_state") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "true") ||
        !expect_word(parser, "metering_state") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "count") ||
        !expect_word(parser, "calculation_count_state") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "calculations") ||
        !expect_word(parser, "calculations_initial") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "0") ||
        !expect_word(parser, "count_update") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "consume_one_at_run_start") ||
        !expect_word(parser, "count_increase") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "prohibited") ||
        !expect_word(parser, "calculations_update") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "increment_one_at_run_start") ||
        !expect_word(parser, "count_minimum") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "1") ||
        !expect_word(parser, "count_controls_execution") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "true") ||
        !expect_word(parser, "count_on_calculation_failure") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "consumed") ||
        !expect_word(parser, "calculations_on_calculation_failure") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "incremented") ||
        !expect_word(parser, "history") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "disabled") ||
        !expect_word(parser, "storage_file") ||
        !expect_word(parser, "=") ||
        !consume_word(parser, filename, filename_length) ||
        !expect_word(parser, "commit:") ||
        !expect_word(parser, "write") ||
        !expect_word(parser, "complete") ||
        !expect_word(parser, "snapshot") ||
        !expect_word(parser, "to") ||
        !expect_word(parser, "temporary") ||
        !expect_word(parser, "file") ||
        !expect_word(parser, "in") ||
        !expect_word(parser, "the") ||
        !expect_word(parser, "same") ||
        !expect_word(parser, "directory") ||
        !expect_word(parser, "synchronize") ||
        !expect_word(parser, "temporary") ||
        !expect_word(parser, "file") ||
        !expect_word(parser, "before") ||
        !expect_word(parser, "replacement") ||
        !expect_word(parser, "atomically") ||
        !expect_word(parser, "replace") ||
        !expect_word(parser, "storage_file") ||
        !expect_word(parser, "with") ||
        !expect_word(parser, "temporary") ||
        !expect_word(parser, "file") ||
        !expect_word(parser, "synchronize") ||
        !expect_word(parser, "parent") ||
        !expect_word(parser, "directory") ||
        !expect_word(parser, "where") ||
        !expect_word(parser, "supported") ||
        !expect_word(parser, "on_pre_commit_failure:") ||
        !expect_word(parser, "preserve") ||
        !expect_word(parser, "previous") ||
        !expect_word(parser, "storage_file") ||
        !expect_word(parser, "report") ||
        !expect_word(parser, "the") ||
        !expect_word(parser, "error;") ||
        !expect_word(parser, "do") ||
        !expect_word(parser, "not") ||
        !expect_word(parser, "report") ||
        !expect_word(parser, "a") ||
        !expect_word(parser, "successful") ||
        !expect_word(parser, "state") ||
        !expect_word(parser, "update") ||
        !expect_word(parser, "post_replace_sync_failure:") ||
        !expect_word(parser, "report") ||
        !expect_word(parser, "the") ||
        !expect_word(parser, "error") ||
        !expect_word(parser, "and") ||
        !expect_word(parser, "that") ||
        !expect_word(parser, "durability") ||
        !expect_word(parser, "is") ||
        !expect_word(parser, "uncertain;") ||
        !expect_word(parser, "the") ||
        !expect_word(parser, "replacement") ||
        !expect_word(parser, "may") ||
        !expect_word(parser, "be") ||
        !expect_word(parser, "visible") ||
        !expect_word(parser, "references:") ||
        !expect_word(parser, "https://pubs.opengroup.org/onlinepubs/9799919799/functions/rename.html") ||
        !expect_word(parser, "https://pubs.opengroup.org/onlinepubs/9799919799/functions/fsync.html") ||
        !expect_word(parser, "status") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "implemented_in_C_logic_runner") ||
        !expect_word(parser, "w_runtime") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "not_implemented") ||
        !expect_word(parser, "final_runtime") ||
        !expect_word(parser, "=") ||
        !expect_word(parser, "direct_metered_calculation")) {
        return false;
    }

    *run_status_in_progress = false;
    *direct_resource_run = false;
    *count_refund_after_process = false;
    skip_whitespace(parser);
    if (parser->position < parser->length) {
        if (!expect_word(parser, "execution_state") ||
            !expect_word(parser, "=") ||
            !expect_word(parser, "run_on_input") ||
            !expect_word(parser, "run_output") ||
            !expect_word(parser, "=") ||
            !expect_word(parser, "one_run") ||
            !expect_word(parser, "run_status") ||
            !expect_word(parser, "=") ||
            !expect_word(parser, "completed_on_success")) {
            return false;
        }
        if (parser->position < parser->length) {
            if (!expect_word(parser, "execution_mode") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "direct") ||
                !expect_word(parser, "run_phase") ||
                !expect_word(parser, "=") ||
            !expect_word(parser, "calculate_persist_output") ||
                !expect_word(parser, "run_process") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "state_calculation") ||
                !expect_word(parser, "counting_state") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "count") ||
                !expect_word(parser, "counting_update") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "at_run_start") ||
                !expect_word(parser, "counting_rule") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "consume_one") ||
                !expect_word(parser, "calculation_run") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "one_direct_run") ||
                !expect_word(parser, "resource_type") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "calculation_data") ||
                !expect_word(parser, "data_source") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "command_line_or_latest_snapshot") ||
                !expect_word(parser, "data_fallback") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "latest_snapshot_when_tuple_omitted") ||
                !expect_word(parser, "data_override") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "complete_command_line_tuple") ||
                !expect_word(parser, "data_partial_input") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "report_error") ||
                !expect_word(parser, "direct_run") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "true") ||
                !expect_word(parser, "calculation_data") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "left_operator_right") ||
                !expect_word(parser, "data_validation") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "required") ||
                !expect_word(parser, "operation_type") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "arithmetic") ||
                !expect_word(parser, "operation_data") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "left_operator_right") ||
                !expect_word(parser, "operation_operator") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "operator")) {
                return false;
            }
            if (parser->position < parser->length) {
                if (!expect_word(parser, "counted_run") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "true") ||
                    !expect_word(parser, "run_is_counted") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "once") ||
                    !expect_word(parser, "counting_phase") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "run_start") ||
                    !expect_word(parser, "calculation_count") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "calculations") ||
                    !expect_word(parser, "process_count") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "calculations") ||
                    !expect_word(parser, "counted_calculation") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "true") ||
                    !expect_word(parser, "state_calculation_count") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "calculations") ||
                    !expect_word(parser, "count_before_run") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "persisted_or_initial") ||
                    !expect_word(parser, "count_after_run") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "count_minus_one") ||
                    !expect_word(parser, "calculation_count_after_run") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "calculations_plus_one") ||
                    !expect_word(parser, "process_state") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "counting_calculation_process") ||
                    !expect_word(parser, "count_process") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "consume_then_calculate") ||
                    !expect_word(parser, "state_process") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "persist_count_and_calculation") ||
                    !expect_word(parser, "calculation_process") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "direct_once") ||
                    !expect_word(parser, "run_process_order") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "validate_data") ||
                    !expect_word(parser, "count_at_start") ||
                    !expect_word(parser, "calculate") ||
                    !expect_word(parser, "persist_state") ||
                    !expect_word(parser, "output") ||
                    !expect_word(parser, "on_calculation_success:") ||
                    !expect_word(parser, "mark") ||
                    !expect_word(parser, "run_status") ||
                    !expect_word(parser, "completed") ||
                    !expect_word(parser, "persist") ||
                    !expect_word(parser, "calculation_result") ||
                    !expect_word(parser, "and") ||
                    !expect_word(parser, "process_state_result") ||
                    !expect_word(parser, "keep") ||
                    !expect_word(parser, "counted_calculation") ||
                    !expect_word(parser, "true") ||
                    !expect_word(parser, "on_calculation_failure:") ||
                    !expect_word(parser, "keep") ||
                    !expect_word(parser, "count") ||
                    !expect_word(parser, "consumed") ||
                    !expect_word(parser, "keep") ||
                    !expect_word(parser, "calculations") ||
                    !expect_word(parser, "incremented") ||
                    !expect_word(parser, "preserve") ||
                    !expect_word(parser, "previous") ||
                    !expect_word(parser, "calculation_state_result") ||
                    !expect_word(parser, "report") ||
                    !expect_word(parser, "error") ||
                    !expect_word(parser, "run_data_fields") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "run_number") ||
                    !expect_word(parser, "input_left") ||
                    !expect_word(parser, "input_operator") ||
                    !expect_word(parser, "input_right") ||
                    !expect_word(parser, "operation_type") ||
                    !expect_word(parser, "calculation_expression") ||
                    !expect_word(parser, "output_result") ||
                    !expect_word(parser, "count_before") ||
                    !expect_word(parser, "count_after") ||
                    !expect_word(parser, "run_number") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "calculations") ||
                    !expect_word(parser, "run_data_source") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "current_invocation") ||
                    !expect_word(parser, "run_data_persistence") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "latest_snapshot") ||
                    !expect_word(parser, "run_data_history") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "disabled") ||
                    !expect_word(parser, "run_data_on_success") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "emit_and_persist") ||
                    !expect_word(parser, "run_data_on_failure") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "update_inputs_and_counters_preserve_last_result") ||
                    !expect_word(parser, "calculation_expression") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "left_operator_right") ||
                    !expect_word(parser, "count_exhaustion") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "reinitialize") ||
                    !expect_word(parser, "count_reset_value") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "initial_count") ||
                    !expect_word(parser, "count_reinitialize_phase") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "next_run_start") ||
                    !expect_word(parser, "count_reinitialized_run_is_counted") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "true") ||
                    !expect_word(parser, "count_reinitialized") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "reported_in_run_data") ||
                    !expect_word(parser, "run_structure") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "one_process_one_calculation_state") ||
                    !expect_word(parser, "process_instances_per_run") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "1") ||
                    !expect_word(parser, "calculation_state_instances_per_process") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "1") ||
                    !expect_word(parser, "calculation_instances_per_process") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "1") ||
                    !expect_word(parser, "state_process_cardinality") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "one_to_one") ||
                    !expect_word(parser, "state_input_to_calculation") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "direct") ||
                    !expect_word(parser, "calculation_result_to_process") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "direct") ||
                    !expect_word(parser, "timing_scope") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "arithmetic_call_only") ||
                    !expect_word(parser, "timing_clock") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "monotonic") ||
                    !expect_word(parser, "timing_unit") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "nanoseconds") ||
                    !expect_word(parser, "calculation_elapsed_data") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "emitted_and_persisted") ||
                    !expect_word(parser, "hard_real_time_guarantee") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "none") ||
                    !expect_word(parser, "direct_input_data") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "left_operator_right") ||
                    !expect_word(parser, "direct_output_fields") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "run_status") ||
                    !expect_word(parser, "run_number") ||
                    !expect_word(parser, "calculation_result") ||
                    !expect_word(parser, "count") ||
                    !expect_word(parser, "count_update_elapsed_ns") ||
                    !expect_word(parser, "calculation_elapsed_ns") ||
                    !expect_word(parser, "direct_output_channel") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "stdout") ||
                    !expect_word(parser, "direct_output_frequency") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "once_on_success") ||
                    !expect_word(parser, "count_timing_scope") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "count_state_registration") ||
                    !expect_word(parser, "count_update_elapsed_data") ||
                    !expect_word(parser, "=") ||
                    !expect_word(parser, "emitted_and_persisted")) {
                    return false;
                }
            }
            *direct_resource_run = true;
        }
        skip_whitespace(parser);
        if (parser->position < parser->length) {
            if (!expect_word(parser, "count_refund") ||
                !expect_word(parser, "=") ||
                !expect_word(parser, "always_after_process")) {
                return false;
            }
            *count_refund_after_process = true;
        }
        *run_status_in_progress = true;
    }

    if (*filename_length != sizeof("arithmetic.state") - 1 ||
        memcmp(*filename, "arithmetic.state", *filename_length) != 0) {
        return set_error(parser, "state filename must be arithmetic.state");
    }

    skip_whitespace(parser);
    if (parser->position != parser->length) {
        return set_error(parser, "unexpected trailing state declaration");
    }
    return true;
}

static bool make_state_path(const char *logic_path, const char *filename,
                            size_t filename_length, char **state_path)
{
    size_t directory_length = 0;
    const char *separator = strrchr(logic_path, '/');
#ifdef _WIN32
    const char *backslash = strrchr(logic_path, '\\');
    if (backslash != NULL &&
        (separator == NULL || backslash > separator)) {
        separator = backslash;
    }
#endif
    if (separator != NULL) {
        directory_length = (size_t)(separator - logic_path) + 1;
    }
    if (directory_length > SIZE_MAX - filename_length - 1) {
        fprintf(stderr, "%s: state path is too long\n", logic_path);
        return false;
    }

    char *path = malloc(directory_length + filename_length + 1);
    if (path == NULL) {
        fprintf(stderr, "%s: out of memory while creating state path\n",
                logic_path);
        return false;
    }
    memcpy(path, logic_path, directory_length);
    memcpy(path + directory_length, filename, filename_length);
    path[directory_length + filename_length] = '\0';
    *state_path = path;
    return true;
}

static bool read_state_count(const char *path, size_t initial_count,
                             long long *count)
{
    if (initial_count > (size_t)LLONG_MAX) {
        fprintf(stderr, "%s: initial count is out of range\n", path);
        return false;
    }

    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        if (errno == ENOENT) {
            *count = (long long)initial_count;
            return true;
        }
        fprintf(stderr, "%s: cannot read state count: %s\n",
                path, strerror(errno));
        return false;
    }

    bool found = false;
    bool success = true;
    long long parsed_count = (long long)initial_count;
    char line[128];
    while (fgets(line, sizeof(line), file) != NULL) {
        if (strncmp(line, "count=", sizeof("count=") - 1) != 0) {
            continue;
        }
        if (found) {
            fprintf(stderr, "%s: duplicate count in state snapshot\n", path);
            success = false;
            break;
        }

        char *value = line + sizeof("count=") - 1;
        size_t length = strlen(value);
        while (length > 0 &&
               (value[length - 1] == '\n' || value[length - 1] == '\r')) {
            value[--length] = '\0';
        }
        errno = 0;
        char *end;
        long long current_count = strtoll(value, &end, 10);
        if (errno == ERANGE || end == value || *end != '\0') {
            fprintf(stderr, "%s: invalid count in state snapshot\n", path);
            success = false;
            break;
        }
        parsed_count = current_count;
        found = true;
    }
    if (ferror(file)) {
        fprintf(stderr, "%s: cannot read state snapshot: %s\n",
                path, strerror(errno));
        success = false;
    }
    if (fclose(file) != 0) {
        fprintf(stderr, "%s: cannot close state snapshot: %s\n",
                path, strerror(errno));
        success = false;
    }
    if (success) {
        *count = parsed_count;
    }
    return success;
}

static bool make_state_snapshot(const LogicInputs *inputs,
                                double calculation_result, double run_result,
                                size_t results, long long calculations,
                                long long count,
                                size_t iterations,
                                bool run_status_in_progress,
                                bool direct_resource_run,
                                bool count_refund_after_process,
                                bool count_reinitialized,
                                bool inputs_from_snapshot,
                                uint64_t count_update_elapsed_ns,
                                uint64_t calculation_elapsed_ns,
                                char *snapshot, size_t capacity,
                                size_t *length)
{
    int written;
    if (run_status_in_progress && direct_resource_run) {
        written = snprintf(snapshot, capacity,
                           "data_state_left=%.17g\n"
                           "data_state_right=%.17g\n"
                           "calculation_state_operator=%c\n"
                           "calculation_state_result=%.17g\n"
                           "process_state_result=%.17g\n"
                           "results=%zu\ncalculations=%lld\n"
                           "count=%lld\ncount_reinitialized=%s\n"
                           "count_refund=%s\n"
                           "count_process=%s\n"
                           "iterations=%zu\n"
                           "execution_state=completed\n"
                           "run_output=one_run\n"
                           "run_status=completed\n"
                           "execution_mode=direct\n"
                           "run_phase=calculation_completed\n"
                           "run_process=state_calculation\n"
                           "counting_state=count\n"
                           "counting_update=at_run_start\n"
                           "counting_rule=consume_one\n"
                           "calculation_run=one_direct_run\n"
                           "resource_type=calculation_data\n"
                           "direct_run=true\n"
                           "calculation_data=left_operator_right\n"
                           "data_validation=required\n"
                           "counted_run=true\n"
                           "run_is_counted=once\n"
                           "counting_phase=run_start\n"
                           "counted_calculation=true\n"
                           "count_before_run=persisted_or_initial\n"
                           "count_after_run=%s\n"
                           "calculation_count_after_run=calculations_plus_one\n"
                           "state_process=persist_count_and_calculation\n"
                           "calculation_process=direct_once\n"
                           "run_number=%lld\n"
                           "input_left=%.17g\n"
                           "input_operator=%c\n"
                           "input_right=%.17g\n"
                           "operation_type=arithmetic\n"
                           "calculation_expression=%.17g%c%.17g\n"
                           "output_result=%.17g\n"
                           "count_before=%lld\n"
                           "count_after=%lld\n"
                           "run_data_source=current_invocation\n"
                           "run_data_persistence=latest_snapshot\n"
                           "run_data_history=disabled\n"
                           "count_exhaustion=reinitialize\n"
                           "count_reset_value=initial_count\n"
                           "count_reinitialize_phase=next_run_start\n"
                           "count_reinitialized_run_is_counted=true\n"
                           "data_source=%s\n"
                           "run_structure=one_process_one_calculation_state\n"
                           "process_instances_per_run=1\n"
                           "calculation_state_instances_per_process=1\n"
                           "calculation_instances_per_process=1\n"
                           "state_process_cardinality=one_to_one\n"
                           "state_input_to_calculation=direct\n"
                           "calculation_result_to_process=direct\n"
                           "calculation_elapsed_ns=%llu\n"
                           "timing_scope=arithmetic_call_only\n"
                           "timing_clock=monotonic\n"
                           "timing_unit=nanoseconds\n"
                           "hard_real_time_guarantee=none\n"
                           "direct_input_data=left_operator_right\n"
                           "direct_output_fields=run_status run_number "
                           "calculation_result count count_update_elapsed_ns "
                           "calculation_elapsed_ns\n"
                           "direct_output_channel=stdout\n"
                           "direct_output_frequency=once_on_success\n"
                           "count_timing_scope=count_state_registration\n"
                           "count_update_elapsed_ns=%llu\n",
                           inputs->left, inputs->right,
                           inputs->arithmetic_operator, calculation_result,
                           run_result, results, calculations, count,
                           count_reinitialized ? "true" : "false",
                           count_refund_after_process
                               ? "always_after_process"
                               : "none",
                           count_refund_after_process
                               ? "consume_calculate_refund"
                               : "consume_then_calculate",
                           iterations,
                           count_refund_after_process
                               ? "count_returned"
                               : "count_minus_one",
                           calculations,
                           inputs->left,
                           inputs->arithmetic_operator, inputs->right,
                           inputs->left, inputs->arithmetic_operator,
                           inputs->right, run_result,
                           count + (count_refund_after_process ? 0 : 1),
                           count,
                           inputs_from_snapshot
                               ? "latest_snapshot"
                               : "command_line",
                           (unsigned long long)calculation_elapsed_ns,
                           (unsigned long long)count_update_elapsed_ns);
    } else if (run_status_in_progress) {
        written = snprintf(snapshot, capacity,
                           "data_state_left=%.17g\n"
                           "data_state_right=%.17g\n"
                           "calculation_state_operator=%c\n"
                           "calculation_state_result=%.17g\n"
                           "process_state_result=%.17g\n"
                           "results=%zu\ncalculations=%lld\n"
                           "count=%lld\niterations=%zu\n"
                           "execution_state=in_progress\n"
                           "run_output=one_run\n"
                           "run_status=in_progress\n",
                           inputs->left, inputs->right,
                           inputs->arithmetic_operator, calculation_result,
                           run_result, results, calculations, count,
                           iterations);
    } else {
        written = snprintf(snapshot, capacity,
                           "data_state_left=%.17g\n"
                           "data_state_right=%.17g\n"
                           "calculation_state_operator=%c\n"
                           "calculation_state_result=%.17g\n"
                           "process_state_result=%.17g\n"
                           "results=%zu\ncalculations=%lld\n"
                           "count=%lld\niterations=%zu\n",
                           inputs->left, inputs->right,
                           inputs->arithmetic_operator, calculation_result,
                           run_result, results, calculations, count,
                           iterations);
    }
    if (written < 0 || (size_t)written >= capacity) {
        fprintf(stderr, "state snapshot is too large\n");
        return false;
    }
    *length = (size_t)written;
    return true;
}

#ifndef _WIN32
static bool sync_parent_directory(const char *path)
{
    char *directory = malloc(strlen(path) + 1);
    if (directory == NULL) {
        fprintf(stderr, "%s: out of memory while syncing state directory\n",
                path);
        return false;
    }
    strcpy(directory, path);
    char *separator = strrchr(directory, '/');
    if (separator == NULL) {
        strcpy(directory, ".");
    } else if (separator == directory) {
        separator[1] = '\0';
    } else {
        *separator = '\0';
    }

    int descriptor = open(directory, O_RDONLY);
    if (descriptor < 0) {
        fprintf(stderr, "%s: cannot open state directory: %s\n",
                directory, strerror(errno));
        free(directory);
        return false;
    }
    bool success = true;
    if (fsync(descriptor) != 0) {
        int error = errno;
        bool unsupported = error == EINVAL;
#ifdef ENOTSUP
        unsupported = unsupported || error == ENOTSUP;
#endif
#ifdef EOPNOTSUPP
        unsupported = unsupported || error == EOPNOTSUPP;
#endif
        if (unsupported) {
            fprintf(stderr, "%s: directory sync is not supported\n",
                    directory);
        } else {
            fprintf(stderr, "%s: cannot sync state directory: %s\n",
                    directory, strerror(error));
            success = false;
        }
    }
    if (close(descriptor) != 0) {
        fprintf(stderr, "%s: cannot close state directory: %s\n",
                directory, strerror(errno));
        success = false;
    }
    free(directory);
    return success;
}
#endif

static bool write_state_snapshot(const char *path, const char *snapshot,
                                 size_t length)
{
#ifdef _WIN32
    size_t temporary_capacity = strlen(path) + 64;
    char *temporary_path = malloc(temporary_capacity);
    if (temporary_path == NULL) {
        fprintf(stderr, "%s: out of memory while creating temporary path\n",
                path);
        return false;
    }

    HANDLE file = INVALID_HANDLE_VALUE;
    for (unsigned int attempt = 0; attempt < 1000; attempt++) {
        snprintf(temporary_path, temporary_capacity, "%s.tmp.%u.%u",
                 path, (unsigned int)_getpid(), attempt);
        file = CreateFileA(temporary_path, GENERIC_WRITE, 0, NULL, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE ||
            GetLastError() != ERROR_FILE_EXISTS) {
            break;
        }
    }
    if (file == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "%s: cannot create state temporary file (error %lu)\n",
                path, (unsigned long)GetLastError());
        free(temporary_path);
        return false;
    }

    size_t written = 0;
    bool success = true;
    while (written < length) {
        DWORD chunk = length - written > MAXDWORD
                          ? MAXDWORD
                          : (DWORD)(length - written);
        DWORD count;
        if (!WriteFile(file, snapshot + written, chunk, &count, NULL) ||
            count == 0) {
            fprintf(stderr, "%s: cannot write state snapshot (error %lu)\n",
                    path, (unsigned long)GetLastError());
            success = false;
            break;
        }
        written += count;
    }
    if (success && !FlushFileBuffers(file)) {
        fprintf(stderr, "%s: cannot sync state snapshot (error %lu)\n",
                path, (unsigned long)GetLastError());
        success = false;
    }
    if (!CloseHandle(file)) {
        fprintf(stderr, "%s: cannot close state snapshot (error %lu)\n",
                path, (unsigned long)GetLastError());
        success = false;
    }
    if (success &&
        !MoveFileExA(temporary_path, path,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        fprintf(stderr, "%s: cannot replace state file (error %lu)\n",
                path, (unsigned long)GetLastError());
        success = false;
    }
    if (!success) {
        DeleteFileA(temporary_path);
    }
    free(temporary_path);
    return success;
#else
    size_t temporary_capacity = strlen(path) + sizeof(".tmp.XXXXXX");
    char *temporary_path = malloc(temporary_capacity);
    if (temporary_path == NULL) {
        fprintf(stderr, "%s: out of memory while creating temporary path\n",
                path);
        return false;
    }
    snprintf(temporary_path, temporary_capacity, "%s.tmp.XXXXXX", path);
    int descriptor = mkstemp(temporary_path);
    if (descriptor < 0) {
        fprintf(stderr, "%s: cannot create state temporary file: %s\n",
                path, strerror(errno));
        free(temporary_path);
        return false;
    }

    FILE *file = fdopen(descriptor, "wb");
    if (file == NULL) {
        fprintf(stderr, "%s: cannot open state temporary file: %s\n",
                path, strerror(errno));
        close(descriptor);
        unlink(temporary_path);
        free(temporary_path);
        return false;
    }

    bool success = true;
    if (fwrite(snapshot, 1, length, file) != length) {
        fprintf(stderr, "%s: cannot write state snapshot\n", path);
        success = false;
    }
    if (success && fflush(file) != 0) {
        fprintf(stderr, "%s: cannot flush state snapshot: %s\n",
                path, strerror(errno));
        success = false;
    }
    if (success && fsync(descriptor) != 0) {
        fprintf(stderr, "%s: cannot sync state snapshot: %s\n",
                path, strerror(errno));
        success = false;
    }
    if (fclose(file) != 0) {
        fprintf(stderr, "%s: cannot close state snapshot: %s\n",
                path, strerror(errno));
        success = false;
    }
    if (success && rename(temporary_path, path) != 0) {
        fprintf(stderr, "%s: cannot replace state file: %s\n",
                path, strerror(errno));
        success = false;
    }
    if (success) {
        success = sync_parent_directory(path);
    }
    if (!success) {
        unlink(temporary_path);
    }
    free(temporary_path);
    return success;
#endif
}

static bool read_file(const char *path, char **contents, size_t *length)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        perror(path);
        return false;
    }

    size_t capacity = 4096;
    size_t used = 0;
    char *buffer = malloc(capacity);
    if (buffer == NULL) {
        fprintf(stderr, "%s: out of memory while reading file\n", path);
        fclose(file);
        return false;
    }

    bool success = true;
    for (;;) {
        if (used == capacity) {
            if (capacity > SIZE_MAX / 2) {
                fprintf(stderr, "%s: input file is too large\n", path);
                success = false;
                break;
            }

            size_t new_capacity = capacity * 2;
            char *new_buffer = realloc(buffer, new_capacity);
            if (new_buffer == NULL) {
                fprintf(stderr, "%s: out of memory while reading file\n", path);
                success = false;
                break;
            }
            buffer = new_buffer;
            capacity = new_capacity;
        }

        size_t count = fread(buffer + used, 1, capacity - used, file);
        used += count;
        if (count == 0) {
            if (ferror(file)) {
                fprintf(stderr, "%s: error while reading file\n", path);
                success = false;
            }
            break;
        }
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "%s: error while closing file\n", path);
        success = false;
    }
    if (!success) {
        free(buffer);
        return false;
    }

    buffer[used] = '\0';
    *contents = buffer;
    *length = used;
    return true;
}

static bool read_optional_state_file(const char *path, char **contents,
                                     size_t *length)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        if (errno != ENOENT) {
            fprintf(stderr, "%s: cannot read state snapshot: %s\n",
                    path, strerror(errno));
            return false;
        }
        *contents = malloc(1);
        if (*contents == NULL) {
            fprintf(stderr, "%s: out of memory reading state snapshot\n",
                    path);
            return false;
        }
        (*contents)[0] = '\0';
        *length = 0;
        return true;
    }
    if (fclose(file) != 0) {
        fprintf(stderr, "%s: cannot close state snapshot: %s\n",
                path, strerror(errno));
        return false;
    }
    return read_file(path, contents, length);
}

static bool record_attribution_failure(const char *path,
                                      uint64_t calculation_elapsed_ns)
{
    char *contents;
    size_t contents_length;
    if (!read_file(path, &contents, &contents_length)) {
        return false;
    }

    char run_status_line[64];
    char run_phase_line[64];
    char elapsed_line[64];
    char count_process_line[64];
    char *update_lines[] = {
        run_status_line, run_phase_line, elapsed_line, count_process_line
    };
    const char *update_keys[] = {
        "run_status=", "run_phase=", "calculation_elapsed_ns=",
        "count_process="
    };
    int update_lengths[] = {
        snprintf(run_status_line, sizeof(run_status_line), "run_status=failed\n"),
        snprintf(run_phase_line, sizeof(run_phase_line),
                 "run_phase=calculation_failed\n"),
        snprintf(elapsed_line, sizeof(elapsed_line),
                 "calculation_elapsed_ns=%llu\n",
                 (unsigned long long)calculation_elapsed_ns),
        snprintf(count_process_line, sizeof(count_process_line),
                 "count_process=consume_calculate_refund\n")
    };
    size_t update_count = sizeof(update_keys) / sizeof(update_keys[0]);
    if (contents_length == SIZE_MAX) {
        fprintf(stderr, "%s: failed run snapshot is too large\n", path);
        free(contents);
        return false;
    }
    size_t capacity = contents_length + 1;
    for (size_t i = 0; i < update_count; i++) {
        if (update_lengths[i] < 0 ||
            (size_t)update_lengths[i] >= sizeof(run_status_line) ||
            capacity > SIZE_MAX - (size_t)update_lengths[i]) {
            fprintf(stderr, "%s: failed run snapshot is too large\n", path);
            free(contents);
            return false;
        }
        capacity += (size_t)update_lengths[i];
    }
    char *updated = malloc(capacity);
    if (updated == NULL) {
        fprintf(stderr, "%s: out of memory recording failed run\n", path);
        free(contents);
        return false;
    }

    size_t written = 0;
    size_t position = 0;
    bool field_written[4] = {false, false, false, false};
    while (position < contents_length) {
        size_t line_start = position;
        while (position < contents_length && contents[position] != '\n') {
            position++;
        }
        if (position < contents_length) {
            position++;
        }
        size_t line_length = position - line_start;
        size_t matched_field = update_count;
        for (size_t i = 0; i < update_count; i++) {
            size_t key_length = strlen(update_keys[i]);
            if (line_length >= key_length &&
                memcmp(contents + line_start, update_keys[i], key_length) == 0) {
                matched_field = i;
                break;
            }
        }
        if (matched_field < update_count) {
            if (field_written[matched_field]) {
                fprintf(stderr, "%s: duplicate %s in state snapshot\n",
                        path, update_keys[matched_field]);
                free(updated);
                free(contents);
                return false;
            }
            memcpy(updated + written, update_lines[matched_field],
                   (size_t)update_lengths[matched_field]);
            written += (size_t)update_lengths[matched_field];
            field_written[matched_field] = true;
        } else {
            memcpy(updated + written, contents + line_start, line_length);
            written += line_length;
        }
    }
    if (written > 0 && updated[written - 1] != '\n') {
        updated[written++] = '\n';
    }
    for (size_t i = 0; i < update_count; i++) {
        if (!field_written[i]) {
            memcpy(updated + written, update_lines[i],
                   (size_t)update_lengths[i]);
            written += (size_t)update_lengths[i];
        }
    }

    free(contents);
    bool success = write_state_snapshot(path, updated, written);
    free(updated);
    return success;
}

static bool read_state_calculations(const char *path, const char *contents,
                                   size_t length, long long *calculations)
{
    const char key[] = "calculations=";
    bool found = false;
    long long parsed_calculations = 0;
    size_t position = 0;
    while (position < length) {
        size_t line_start = position;
        while (position < length && contents[position] != '\n') {
            position++;
        }
        size_t line_length = position - line_start;
        if (position < length) {
            position++;
        }
        if (line_length < sizeof(key) - 1 ||
            memcmp(contents + line_start, key, sizeof(key) - 1) != 0) {
            continue;
        }
        if (found) {
            fprintf(stderr, "%s: duplicate calculations in state snapshot\n",
                    path);
            return false;
        }
        const char *value = contents + line_start + sizeof(key) - 1;
        size_t value_length = line_length - (sizeof(key) - 1);
        if (value_length > 0 && value[value_length - 1] == '\r') {
            value_length--;
        }
        char buffer[64];
        if (value_length == 0 || value_length >= sizeof(buffer)) {
            fprintf(stderr, "%s: invalid calculations in state snapshot\n",
                    path);
            return false;
        }
        memcpy(buffer, value, value_length);
        buffer[value_length] = '\0';
        errno = 0;
        char *end;
        long long current_calculations = strtoll(buffer, &end, 10);
        if (errno == ERANGE || end == buffer || *end != '\0' ||
            current_calculations < 0) {
            fprintf(stderr, "%s: invalid calculations in state snapshot\n",
                    path);
            return false;
        }
        parsed_calculations = current_calculations;
        found = true;
    }
    *calculations = parsed_calculations;
    return true;
}

static bool record_state_calculation_start(const char *path,
                                           size_t initial_count,
                                           const LogicInputs *inputs,
                                           bool reinitialize_on_exhaustion,
                                           bool count_refund_after_process,
                                           long long *remaining_count,
                                           long long *calculations,
                                           bool *count_reinitialized)
{
    *count_reinitialized = false;
    long long current_count;
    if (!read_state_count(path, initial_count, &current_count)) {
        return false;
    }
    if (current_count <= 0) {
        if (!reinitialize_on_exhaustion) {
            fprintf(stderr, "%s: count must be positive to run\n", path);
            return false;
        }
        current_count = (long long)initial_count;
        *count_reinitialized = true;
    }

    char *contents;
    size_t contents_length;
    if (!read_optional_state_file(path, &contents, &contents_length)) {
        return false;
    }
    long long current_calculations;
    if (!read_state_calculations(path, contents, contents_length,
                                 &current_calculations)) {
        free(contents);
        return false;
    }
    if (current_calculations == LLONG_MAX) {
        fprintf(stderr, "%s: calculation count is exhausted\n", path);
        free(contents);
        return false;
    }

    char left_line[64];
    char right_line[64];
    char operator_line[64];
    char calculations_line[64];
    char count_line[64];
    char count_reinitialized_line[64];
    char count_refund_line[64];
    char *update_lines[] = {
        left_line, right_line, operator_line, calculations_line, count_line,
        count_reinitialized_line, count_refund_line
    };
    const char *update_keys[] = {
        "data_state_left=", "data_state_right=",
        "calculation_state_operator=", "calculations=", "count=",
        "count_reinitialized=", "count_refund="
    };
    int update_lengths[] = {
        snprintf(left_line, sizeof(left_line), "data_state_left=%.17g\n",
                 inputs->left),
        snprintf(right_line, sizeof(right_line), "data_state_right=%.17g\n",
                 inputs->right),
        snprintf(operator_line, sizeof(operator_line),
                 "calculation_state_operator=%c\n",
                 inputs->arithmetic_operator),
        snprintf(calculations_line, sizeof(calculations_line),
                 "calculations=%lld\n", current_calculations + 1),
        snprintf(count_line, sizeof(count_line),
                 "count=%lld\n",
                 count_refund_after_process ? current_count : current_count - 1),
        reinitialize_on_exhaustion
            ? snprintf(count_reinitialized_line,
                       sizeof(count_reinitialized_line),
                       "count_reinitialized=%s\n",
                       *count_reinitialized ? "true" : "false")
            : 0,
        reinitialize_on_exhaustion
            ? snprintf(count_refund_line, sizeof(count_refund_line),
                       "count_refund=%s\n",
                       count_refund_after_process
                           ? "always_after_process"
                           : "none")
            : 0
    };
    size_t update_count = 5 + (reinitialize_on_exhaustion ? 2 : 0);
    if (contents_length > SIZE_MAX - 2) {
        fprintf(stderr, "%s: updated state snapshot is too large\n", path);
        free(contents);
        return false;
    }
    size_t capacity = contents_length + 2;
    for (size_t i = 0; i < update_count; i++) {
        if (update_lengths[i] < 0 ||
            (size_t)update_lengths[i] >= sizeof(left_line) ||
            capacity > SIZE_MAX - (size_t)update_lengths[i]) {
            fprintf(stderr, "%s: updated state snapshot is too large\n", path);
            free(contents);
            return false;
        }
        capacity += (size_t)update_lengths[i];
    }
    char *updated = malloc(capacity);
    if (updated == NULL) {
        fprintf(stderr, "%s: out of memory updating state counters\n", path);
        free(contents);
        return false;
    }

    size_t written = 0;
    size_t position = 0;
    bool field_written[7] = {
        false, false, false, false, false, false, false
    };
    while (position < contents_length) {
        size_t line_start = position;
        while (position < contents_length && contents[position] != '\n') {
            position++;
        }
        if (position < contents_length) {
            position++;
        }
        size_t line_length = position - line_start;
        size_t matched_field = update_count;
        for (size_t i = 0; i < update_count; i++) {
            size_t key_length = strlen(update_keys[i]);
            if (line_length >= key_length &&
                memcmp(contents + line_start, update_keys[i], key_length) == 0) {
                matched_field = i;
                break;
            }
        }
        if (matched_field < update_count) {
            if (field_written[matched_field]) {
                fprintf(stderr, "%s: duplicate %s in state snapshot\n",
                        path, update_keys[matched_field]);
                free(updated);
                free(contents);
                return false;
            }
            memcpy(updated + written, update_lines[matched_field],
                   (size_t)update_lengths[matched_field]);
            written += (size_t)update_lengths[matched_field];
            field_written[matched_field] = true;
            continue;
        }
        bool is_iterations = line_length >= sizeof("iterations=") - 1 &&
                             memcmp(contents + line_start, "iterations=",
                                    sizeof("iterations=") - 1) == 0;
        if (is_iterations) {
            for (size_t i = 0; i < update_count; i++) {
                if (!field_written[i]) {
                    memcpy(updated + written, update_lines[i],
                           (size_t)update_lengths[i]);
                    written += (size_t)update_lengths[i];
                    field_written[i] = true;
                }
            }
        }
        memcpy(updated + written, contents + line_start, line_length);
        written += line_length;
    }
    if (written > 0 && updated[written - 1] != '\n') {
        updated[written++] = '\n';
    }
    for (size_t i = 0; i < update_count; i++) {
        if (!field_written[i]) {
            memcpy(updated + written, update_lines[i],
                   (size_t)update_lengths[i]);
            written += (size_t)update_lengths[i];
            field_written[i] = true;
        }
    }
    free(contents);

    bool success = write_state_snapshot(path, updated, written);
    free(updated);
    if (success) {
        *remaining_count = count_refund_after_process
                               ? current_count
                               : current_count - 1;
        *calculations = current_calculations + 1;
    }
    return success;
}

static bool parse_boolean_input(const char *assignment, const char *value,
                                size_t name_length, LogicInputs *inputs)
{
    bool parsed_value;
    if (strcmp(value, "true") == 0) {
        parsed_value = true;
    } else if (strcmp(value, "false") == 0) {
        parsed_value = false;
    } else {
        fprintf(stderr, "input value must be 'true' or 'false': %s\n",
                assignment);
        return false;
    }

    if (name_length == sizeof("runtime_is_w") - 1 &&
        memcmp(assignment, "runtime_is_w", name_length) == 0) {
        if (inputs->has_runtime_is_w) {
            fprintf(stderr, "duplicate input: runtime_is_w\n");
            return false;
        }
        inputs->runtime_is_w = parsed_value;
        inputs->has_runtime_is_w = true;
    } else if (name_length == sizeof("program_is_w") - 1 &&
               memcmp(assignment, "program_is_w", name_length) == 0) {
        if (inputs->has_program_is_w) {
            fprintf(stderr, "duplicate input: program_is_w\n");
            return false;
        }
        inputs->program_is_w = parsed_value;
        inputs->has_program_is_w = true;
    } else if (name_length == sizeof("direct_logic_run") - 1 &&
               memcmp(assignment, "direct_logic_run", name_length) == 0) {
        if (inputs->has_direct_logic_run) {
            fprintf(stderr, "duplicate input: direct_logic_run\n");
            return false;
        }
        inputs->direct_logic_run = parsed_value;
        inputs->has_direct_logic_run = true;
    } else if (name_length == sizeof("this_run_counts_once") - 1 &&
               memcmp(assignment, "this_run_counts_once", name_length) == 0) {
        if (inputs->has_this_run_counts_once) {
            fprintf(stderr, "duplicate input: this_run_counts_once\n");
            return false;
        }
        inputs->this_run_counts_once = parsed_value;
        inputs->has_this_run_counts_once = true;
    } else {
        fprintf(stderr, "unknown input name: %.*s\n",
                (int)name_length, assignment);
        return false;
    }
    return true;
}

static bool parse_calculation_input(const char *assignment, const char *value,
                                    size_t name_length, LogicInputs *inputs)
{
    if (name_length == sizeof("operator") - 1 &&
        memcmp(assignment, "operator", name_length) == 0) {
        if (inputs->has_arithmetic_operator) {
            fprintf(stderr, "duplicate input: operator\n");
            return false;
        }
        if (value[0] == '\0' || value[1] != '\0' ||
            strchr("+-*/", value[0]) == NULL) {
            fprintf(stderr, "operator must be one of '+', '-', '*', '/': %s\n",
                    assignment);
            return false;
        }
        inputs->arithmetic_operator = value[0];
        inputs->has_arithmetic_operator = true;
        return true;
    }

    double parsed_value;
    bool is_left = name_length == sizeof("left") - 1 &&
                   memcmp(assignment, "left", name_length) == 0;
    bool is_right = name_length == sizeof("right") - 1 &&
                    memcmp(assignment, "right", name_length) == 0;
    if (!is_left && !is_right) {
        return false;
    }
    if ((is_left && inputs->has_left) || (is_right && inputs->has_right)) {
        fprintf(stderr, "duplicate input: %.*s\n", (int)name_length, assignment);
        return false;
    }

    errno = 0;
    char *end;
    parsed_value = strtod(value, &end);
    if (value == end || *end != '\0' || errno == ERANGE ||
        !isfinite(parsed_value)) {
        fprintf(stderr, "input must be a finite number: %s\n", assignment);
        return false;
    }

    if (is_left) {
        inputs->left = parsed_value;
        inputs->has_left = true;
    } else {
        inputs->right = parsed_value;
        inputs->has_right = true;
    }
    return true;
}

static bool read_state_calculation_inputs(const char *path,
                                         LogicInputs *inputs)
{
    char *contents;
    size_t length;
    if (!read_file(path, &contents, &length)) {
        return false;
    }

    const char *keys[] = {
        "data_state_left=", "calculation_state_operator=",
        "data_state_right="
    };
    const char *names[] = {"left", "operator", "right"};
    const size_t name_lengths[] = {4, 8, 5};
    bool found[] = {false, false, false};
    size_t position = 0;
    while (position < length) {
        size_t line_start = position;
        while (position < length && contents[position] != '\n') {
            position++;
        }
        size_t line_length = position - line_start;
        if (position < length) {
            position++;
        }
        if (line_length > 0 && contents[line_start + line_length - 1] == '\r') {
            line_length--;
        }

        for (size_t field = 0; field < sizeof(keys) / sizeof(keys[0]); field++) {
            size_t key_length = strlen(keys[field]);
            if (line_length < key_length ||
                memcmp(contents + line_start, keys[field], key_length) != 0) {
                continue;
            }
            if (found[field]) {
                fprintf(stderr, "%s: duplicate saved input '%s'\n",
                        path, names[field]);
                free(contents);
                return false;
            }
            size_t value_length = line_length - key_length;
            char value[128];
            if (value_length == 0 || value_length >= sizeof(value)) {
                fprintf(stderr, "%s: invalid saved input '%s'\n",
                        path, names[field]);
                free(contents);
                return false;
            }
            memcpy(value, contents + line_start + key_length, value_length);
            value[value_length] = '\0';
            if (!parse_calculation_input(names[field], value,
                                         name_lengths[field], inputs)) {
                free(contents);
                return false;
            }
            found[field] = true;
            break;
        }
    }
    free(contents);

    for (size_t field = 0; field < sizeof(found) / sizeof(found[0]); field++) {
        if (!found[field]) {
            fprintf(stderr, "%s: saved input '%s' is missing\n",
                    path, names[field]);
            return false;
        }
    }
    return true;
}

static bool is_calculation_input_name(const char *assignment,
                                     size_t name_length)
{
    return (name_length == sizeof("left") - 1 &&
            memcmp(assignment, "left", name_length) == 0) ||
           (name_length == sizeof("operator") - 1 &&
            memcmp(assignment, "operator", name_length) == 0) ||
           (name_length == sizeof("right") - 1 &&
            memcmp(assignment, "right", name_length) == 0);
}

static bool is_calculation_values_input_name(const char *assignment,
                                             size_t name_length)
{
    return name_length == sizeof("calculation_values") - 1 &&
           memcmp(assignment, "calculation_values", name_length) == 0;
}

static bool calculate(double left, char operation, double right,
                      double *result, const char **error_message)
{
    if (operation == '/' && right == 0.0) {
        *error_message = "division by zero";
        return false;
    }

    switch (operation) {
    case '+':
        *result = left + right;
        break;
    case '-':
        *result = left - right;
        break;
    case '*':
        *result = left * right;
        break;
    case '/':
        *result = left / right;
        break;
    default:
        *error_message = "unsupported operator";
        return false;
    }

    if (!isfinite(*result)) {
        *error_message = "arithmetic result is out of range";
        return false;
    }
    return true;
}

static bool monotonic_nanoseconds(uint64_t *timestamp)
{
#ifdef _WIN32
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;
    if (!QueryPerformanceFrequency(&frequency) ||
        !QueryPerformanceCounter(&counter) ||
        frequency.QuadPart <= 0 || counter.QuadPart < 0) {
        fprintf(stderr, "cannot read monotonic clock (error %lu)\n",
                (unsigned long)GetLastError());
        return false;
    }
    uint64_t ticks = (uint64_t)counter.QuadPart;
    uint64_t ticks_per_second = (uint64_t)frequency.QuadPart;
    uint64_t seconds = ticks / ticks_per_second;
    uint64_t remaining_ticks = ticks % ticks_per_second;
    if (seconds > UINT64_MAX / UINT64_C(1000000000)) {
        fprintf(stderr, "monotonic clock value is out of range\n");
        return false;
    }
    uint64_t fraction = (uint64_t)(
        (long double)remaining_ticks * 1000000000.0L / ticks_per_second);
    *timestamp = seconds * UINT64_C(1000000000) + fraction;
    return true;
#else
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        fprintf(stderr, "cannot read monotonic clock: %s\n", strerror(errno));
        return false;
    }
    if (now.tv_sec < 0 ||
        (uint64_t)now.tv_sec > UINT64_MAX / UINT64_C(1000000000)) {
        fprintf(stderr, "monotonic clock value is out of range\n");
        return false;
    }
    uint64_t seconds = (uint64_t)now.tv_sec;
    uint64_t fraction = (uint64_t)now.tv_nsec;
    if (seconds * UINT64_C(1000000000) > UINT64_MAX - fraction) {
        fprintf(stderr, "monotonic clock value is out of range\n");
        return false;
    }
    *timestamp = seconds * UINT64_C(1000000000) + fraction;
    return true;
#endif
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 10) {
        fprintf(stderr,
                "usage: %s <logic-file> [runtime_is_w=true|false] "
                "[program_is_w=true|false] [direct_logic_run=true|false] "
                "[this_run_counts_once=true|false] [run_count=<integer>] "
                "[left=<number>] [operator=+|-|*|/] [right=<number>] "
                "[calculation_values=<number>[,...]]\n",
                argv[0]);
        return 2;
    }

    LogicInputs inputs = {0};
    for (int i = 2; i < argc; i++) {
        const char *assignment = argv[i];
        const char *separator = strchr(assignment, '=');
        if (separator == NULL) {
            fprintf(stderr, "invalid input assignment: %s\n", assignment);
            return 2;
        }

        size_t name_length = (size_t)(separator - assignment);
        const char *value = separator + 1;
        if (name_length == sizeof("run_count") - 1 &&
            memcmp(assignment, "run_count", name_length) == 0) {
            if (inputs.has_run_count) {
                fprintf(stderr, "duplicate input: run_count\n");
                return 2;
            }
            if (*value == '\0') {
                fprintf(stderr, "run_count must be a non-negative integer\n");
                return 2;
            }
            for (const unsigned char *digit = (const unsigned char *)value;
                 *digit != '\0'; digit++) {
                if (!isdigit(*digit)) {
                    fprintf(stderr, "run_count must be a non-negative integer\n");
                    return 2;
                }
            }

            errno = 0;
            char *end;
            unsigned long long run_count = strtoull(value, &end, 10);
            if (errno == ERANGE || *end != '\0') {
                fprintf(stderr, "run_count is out of range\n");
                return 2;
            }
            inputs.run_count = run_count;
            inputs.has_run_count = true;
        } else if (is_calculation_values_input_name(assignment,
                                                    name_length)) {
            if (inputs.has_calculation_values) {
                fprintf(stderr, "duplicate input: calculation_values\n");
                return 2;
            }
            inputs.calculation_values = value;
            inputs.has_calculation_values = true;
        } else if (is_calculation_input_name(assignment, name_length)) {
            if (!parse_calculation_input(assignment, value, name_length,
                                         &inputs)) {
                return 2;
            }
        } else if (!parse_boolean_input(assignment, value, name_length,
                                       &inputs)) {
            return 2;
        }
    }

    char *contents;
    size_t length;
    if (!read_file(argv[1], &contents, &length)) {
        return 1;
    }

    Parser parser = {
        .input = contents,
        .length = length,
        .position = 0,
        .parenthesis_depth = 0,
        .error_position = 0,
        .error_message = NULL,
        .inputs = &inputs,
    };

    skip_whitespace(&parser);
    if (parser.position == parser.length) {
        free(contents);
        return 0;
    }

    bool arithmetic_mode = false;
    bool data_calculation_mode = false;
    bool deweight_mode = false;
    size_t directive_start = parser.position;
    if (consume_literal(&parser, "input") &&
        parser.position < parser.length &&
        isspace((unsigned char)parser.input[parser.position])) {
        data_calculation_mode = true;
        size_t input_declaration_position = parser.position;
        skip_whitespace(&parser);
        if (consume_literal(&parser, "calculation_values") &&
            (parser.position == parser.length ||
             isspace((unsigned char)parser.input[parser.position]))) {
            deweight_mode = true;
        }
        parser.position = input_declaration_position;
    } else {
        parser.position = directive_start;
        if (consume_literal(&parser, "calc") &&
            parser.position < parser.length &&
            isspace((unsigned char)parser.input[parser.position])) {
            arithmetic_mode = true;
        } else {
            parser.position = 0;
        }
    }

    bool parsed;
    if (deweight_mode) {
        parsed = parse_deweight_logic(&parser);
        if (!parsed) {
            fprintf(stderr, "%s: %s at byte %zu\n",
                    argv[1], parser.error_message, parser.error_position);
            free(contents);
            return 1;
        }
        free(contents);
        return run_deweight_logic(argv[1], &inputs) ? 0 : 1;
    }

    if (data_calculation_mode) {
        size_t calculation_count;
        parsed = parse_data_calculation_header(&parser, &calculation_count);
        if (!parsed) {
            fprintf(stderr, "%s: %s at byte %zu\n",
                    argv[1], parser.error_message, parser.error_position);
            free(contents);
            return 1;
        }
        skip_whitespace(&parser);
        bool state_mode = parser.position < parser.length;
        const char *state_filename = NULL;
        size_t state_filename_length = 0;
        size_t state_iterations = 1;
        size_t state_results = 0;
        size_t initial_count = 0;
        bool run_status_in_progress = false;
        bool direct_resource_run = false;
        bool count_refund_after_process = false;
        if (state_mode &&
            !parse_state_declaration(&parser, &state_filename,
                                     &state_filename_length,
                                     &state_iterations, &state_results,
                                     &initial_count,
                                     &run_status_in_progress,
                                     &direct_resource_run,
                                     &count_refund_after_process)) {
            fprintf(stderr, "%s: %s at byte %zu\n",
                    argv[1], parser.error_message, parser.error_position);
            free(contents);
            return 1;
        }
        if (state_mode && state_iterations > MAX_STATE_ITERATIONS) {
            fprintf(stderr, "%s: state iteration count exceeds maximum %u\n",
                    argv[1], MAX_STATE_ITERATIONS);
            free(contents);
            return 1;
        }
        bool has_any_calculation_input =
            inputs.has_left || inputs.has_arithmetic_operator || inputs.has_right;
        bool has_all_calculation_inputs =
            inputs.has_left && inputs.has_arithmetic_operator && inputs.has_right;
        char *state_path = NULL;
        bool inputs_from_snapshot = false;
        if (direct_resource_run && !has_any_calculation_input) {
            if (!make_state_path(argv[1], state_filename,
                                 state_filename_length, &state_path) ||
                !read_state_calculation_inputs(state_path, &inputs)) {
                free(state_path);
                free(contents);
                return 1;
            }
            inputs_from_snapshot = true;
            has_all_calculation_inputs = true;
        }
        if (!has_all_calculation_inputs) {
            fprintf(stderr,
                    "%s: provide left, operator, and right together; "
                    "resource logic can reuse the latest saved inputs when all are omitted\n",
                    argv[1]);
            free(state_path);
            free(contents);
            return 1;
        }
        long long count = 0;
        long long calculations = 0;
        bool count_reinitialized = false;
        uint64_t count_update_elapsed_ns = 0;
        if (state_mode) {
            if (state_path == NULL &&
                !make_state_path(argv[1], state_filename,
                                 state_filename_length, &state_path)) {
                free(state_path);
                free(contents);
                return 1;
            }
            uint64_t count_update_start_ns = 0;
            if (direct_resource_run &&
                !monotonic_nanoseconds(&count_update_start_ns)) {
                free(state_path);
                free(contents);
                return 1;
            }
            if (!record_state_calculation_start(state_path, initial_count,
                                                &inputs, direct_resource_run,
                                                count_refund_after_process,
                                                &count, &calculations,
                                                &count_reinitialized)) {
                free(state_path);
                free(contents);
                return 1;
            }
            if (direct_resource_run) {
                uint64_t count_update_end_ns;
                if (!monotonic_nanoseconds(&count_update_end_ns)) {
                    free(state_path);
                    free(contents);
                    return 1;
                }
                if (count_update_end_ns < count_update_start_ns) {
                    fprintf(stderr, "%s: monotonic clock moved backwards\n",
                            argv[1]);
                    free(state_path);
                    free(contents);
                    return 1;
                }
                count_update_elapsed_ns =
                    count_update_end_ns - count_update_start_ns;
            }
        }
        double result;
        const char *error_message = NULL;
        result = inputs.left;
        size_t run_iterations = state_mode ? state_iterations : 1;
        uint64_t calculation_start_ns = 0;
        uint64_t calculation_elapsed_ns = 0;
        if (direct_resource_run &&
            !monotonic_nanoseconds(&calculation_start_ns)) {
            free(state_path);
            free(contents);
            return 1;
        }
        for (size_t iteration = 0; iteration < run_iterations; iteration++) {
            double next_result;
            if (!calculate(inputs.left, inputs.arithmetic_operator, inputs.right,
                           &next_result, &error_message)) {
                fprintf(stderr, "%s: %s at iteration %zu\n",
                        argv[1], error_message, iteration + 1);
                if (direct_resource_run && count_refund_after_process) {
                    uint64_t calculation_end_ns;
                    if (!monotonic_nanoseconds(&calculation_end_ns)) {
                        free(state_path);
                        free(contents);
                        return 1;
                    }
                    if (calculation_end_ns < calculation_start_ns) {
                        fprintf(stderr,
                                "%s: monotonic clock moved backwards\n",
                                argv[1]);
                        free(state_path);
                        free(contents);
                        return 1;
                    }
                    if (!record_attribution_failure(
                            state_path,
                            calculation_end_ns - calculation_start_ns)) {
                        free(state_path);
                        free(contents);
                        return 1;
                    }
                }
                free(state_path);
                free(contents);
                return 1;
            }
            result = next_result;
        }
        if (direct_resource_run) {
            uint64_t calculation_end_ns;
            if (!monotonic_nanoseconds(&calculation_end_ns)) {
                free(state_path);
                free(contents);
                return 1;
            }
            if (calculation_end_ns < calculation_start_ns) {
                fprintf(stderr, "%s: monotonic clock moved backwards\n",
                        argv[1]);
                free(state_path);
                free(contents);
                return 1;
            }
            calculation_elapsed_ns = calculation_end_ns - calculation_start_ns;
        }
        char snapshot[2048];
        size_t snapshot_length;
        if (state_mode &&
            !make_state_snapshot(&inputs, result, result, state_results,
                                 calculations, count,
                                 state_iterations,
                                 run_status_in_progress,
                                 direct_resource_run,
                                 count_refund_after_process,
                                 count_reinitialized,
                                 inputs_from_snapshot,
                                 count_update_elapsed_ns,
                                 calculation_elapsed_ns,
                                 snapshot, sizeof(snapshot), &snapshot_length)) {
            free(state_path);
            free(contents);
            return 1;
        }
        if (state_mode &&
            !write_state_snapshot(state_path, snapshot, snapshot_length)) {
            free(state_path);
            free(contents);
            return 1;
        }
        free(contents);
        free(state_path);
        int output_status;
        if (state_mode) {
            if (direct_resource_run) {
                output_status = printf(
                    "left=%.15g operator=%c right=%.15g "
                    "calculation_result=%.15g run_result=%.15g "
                    "results=%zu calculations=%lld count=%lld "
                    "run_status=completed execution_state=completed "
                    "execution_mode=direct run_phase=calculation_completed "
                    "resource_type=calculation_data "
                    "direct_run=true data_validation=required "
                    "counted_run=true run_is_counted=once "
                    "count_process=%s "
                    "run_number=%lld input_left=%.15g input_operator=%c "
                    "input_right=%.15g operation_type=arithmetic "
                    "calculation_expression=%.15g%c%.15g output_result=%.15g "
                    "count_before=%lld count_after=%lld%s "
                    "count_reinitialized=%s data_source=%s "
                    "run_structure=one_process_one_calculation_state "
                    "process_instances_per_run=1 "
                    "calculation_state_instances_per_process=1 "
                    "calculation_instances_per_process=1 "
                    "state_process_cardinality=one_to_one "
                    "state_input_to_calculation=direct "
                    "calculation_result_to_process=direct "
                    "calculation_elapsed_ns=%llu timing_clock=monotonic "
                    "timing_unit=nanoseconds hard_real_time_guarantee=none "
                    "direct_input_data=left_operator_right "
                    "direct_output_channel=stdout "
                    "direct_output_frequency=once_on_success "
                    "count_timing_scope=count_state_registration "
                    "count_update_elapsed_ns=%llu\n",
                    inputs.left, inputs.arithmetic_operator, inputs.right,
                    result, result, state_results, calculations, count,
                    count_refund_after_process
                        ? "consume_calculate_refund"
                        : "consume_then_calculate",
                    calculations, inputs.left, inputs.arithmetic_operator,
                    inputs.right, inputs.left, inputs.arithmetic_operator,
                    inputs.right, result,
                    count + (count_refund_after_process ? 0 : 1), count,
                    count_refund_after_process
                        ? " count_refund=always_after_process"
                        : "",
                    count_reinitialized ? "true" : "false",
                    inputs_from_snapshot ? "latest_snapshot" : "command_line",
                    (unsigned long long)calculation_elapsed_ns,
                    (unsigned long long)count_update_elapsed_ns);
            } else if (run_status_in_progress) {
                output_status = printf(
                    "calculation_result=%.15g run_result=%.15g "
                    "results=%zu calculations=%lld count=%lld "
                    "run_status=in_progress\n",
                    result, result, state_results, calculations, count);
            } else {
                output_status = printf(
                    "calculation_result=%.15g run_result=%.15g "
                    "results=%zu calculations=%lld count=%lld\n",
                    result, result, state_results, calculations, count);
            }
        } else {
            output_status = printf("result=%.15g calculations=%zu\n", result,
                                   calculation_count);
        }
        if (output_status < 0) {
            perror("stdout");
            return 1;
        }
        return 0;
    }

    if (arithmetic_mode) {
        double result;
        parsed = parse_arithmetic_expression(&parser, &result);
        if (parsed) {
            skip_whitespace(&parser);
            if (parser.position != parser.length) {
                parsed = set_error(&parser, "unexpected trailing input");
            }
        }
        if (!parsed) {
            fprintf(stderr, "%s: %s at byte %zu\n",
                    argv[1], parser.error_message, parser.error_position);
            free(contents);
            return 1;
        }
        free(contents);
        if (printf("result=%.15g calculations=1\n", result) < 0) {
            perror("stdout");
            return 1;
        }
        return 0;
    }

    parser.position = 0;
    bool result;
    parsed = parse_expression(&parser, true, &result);
    if (parsed) {
        skip_whitespace(&parser);
        if (parser.position != parser.length) {
            parsed = set_error(&parser, "unexpected trailing input");
        }
    }

    if (!parsed) {
        fprintf(stderr, "%s: %s at byte %zu\n",
                argv[1], parser.error_message, parser.error_position);
        free(contents);
        return 1;
    }

    free(contents);
    if (puts(result ? "true" : "false") == EOF) {
        perror("stdout");
        return 1;
    }
    return 0;
}
