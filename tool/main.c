#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PAREN_DEPTH 256

typedef struct {
    const char *input;
    size_t length;
    size_t position;
    size_t parenthesis_depth;
    size_t error_position;
    const char *error_message;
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

    if (consume_literal(parser, "true")) {
        *value = evaluate;
        return true;
    }
    if (consume_literal(parser, "false")) {
        *value = false;
        return true;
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

    return set_error(parser, "expected 'true', 'false', or '('");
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

    *contents = buffer;
    *length = used;
    return true;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <logic-file>\n", argv[0]);
        return 2;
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
    };
    bool result;
    bool parsed = parse_expression(&parser, true, &result);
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
