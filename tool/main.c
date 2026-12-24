#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PAREN_DEPTH 256

typedef struct {
    bool runtime_is_w;
    bool program_is_w;
    bool direct_logic_run;
    bool this_run_counts_once;
    unsigned long long run_count;
    bool has_runtime_is_w;
    bool has_program_is_w;
    bool has_direct_logic_run;
    bool has_this_run_counts_once;
    bool has_run_count;
} LogicInputs;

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

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 7) {
        fprintf(stderr,
                "usage: %s <logic-file> [runtime_is_w=true|false] "
                "[program_is_w=true|false] [direct_logic_run=true|false] "
                "[this_run_counts_once=true|false] [run_count=<integer>]\n",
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
    if (consume_literal(&parser, "calc") &&
        parser.position < parser.length &&
        isspace((unsigned char)parser.input[parser.position])) {
        arithmetic_mode = true;
    } else {
        parser.position = 0;
    }

    bool parsed;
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
        if (printf("%.15g\n", result) < 0) {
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
