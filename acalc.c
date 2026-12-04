#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VERSION "2.1.0"
#define HISTORY_FILE "calc_history.txt"
#define LOG_SIZE 512
#define PATH_SIZE 4096

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_POW,
    OP_SQRT, OP_ROUND, OP_CEIL, OP_FLOOR
} Operation;

static int history_path(char *path, size_t size) {
    const char *home = getenv("HOME");
    int written;

    if (home != NULL && home[0] != '\0') {
        written = snprintf(path, size, "%s/%s", home, HISTORY_FILE);
    } else {
        written = snprintf(path, size, "%s", HISTORY_FILE);
    }

    return written >= 0 && (size_t)written < size;
}

static int parse_number(const char *text, double *value) {
    char *end = NULL;

    errno = 0;
    double parsed = strtod(text, &end);
    if (text == end || *end != '\0' || errno == ERANGE || !isfinite(parsed)) {
        return 0;
    }

    *value = parsed;
    return 1;
}

static void show_help(void) {
    printf("aCalc %s - command-line calculator\n\n", VERSION);
    printf("Usage: acalc <operation> <number> [number]\n\n");
    printf("Two-number operations:\n");
    printf("  add, sub, mul, div, pow\n\n");
    printf("One-number operations:\n");
    printf("  sqrt, round, ceil, floor\n\n");
    printf("History:\n");
    printf("  acalc history        Show calculation history\n");
    printf("  acalc history clear  Clear calculation history\n\n");
    printf("Other:\n");
    printf("  acalc help           Show this help\n");
}

static int show_history(int clear) {
    char path[PATH_SIZE];
    if (!history_path(path, sizeof(path))) {
        fprintf(stderr, "Error: History file path is too long.\n");
        return 1;
    }

    if (clear) {
        if (remove(path) != 0 && errno != ENOENT) {
            perror("Error: Could not clear history");
            return 1;
        }
        puts("Calculation history cleared.");
        return 0;
    }

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        if (errno == ENOENT) {
            puts("No calculation history yet.");
            return 0;
        }
        perror("Error: Could not open history");
        return 1;
    }

    char line[LOG_SIZE];
    int found = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        fputs(line, stdout);
        found = 1;
    }

    if (ferror(file)) {
        perror("Error: Could not read history");
        fclose(file);
        return 1;
    }
    fclose(file);

    if (!found) puts("No calculation history yet.");
    return 0;
}

static int append_history(const char *entry) {
    char path[PATH_SIZE];
    if (!history_path(path, sizeof(path))) {
        fprintf(stderr, "Warning: Could not save history (path too long).\n");
        return 0;
    }

    FILE *file = fopen(path, "a");
    if (file == NULL) {
        perror("Warning: Could not open history file");
        return 0;
    }

    int ok = fprintf(file, "%s\n", entry) >= 0;
    if (fclose(file) != 0) ok = 0;
    if (!ok) perror("Warning: Could not write history");
    return ok;
}

static int calculate(Operation op, double a, double b, double *result) {
    errno = 0;
    switch (op) {
        case OP_ADD:   *result = a + b; break;
        case OP_SUB:   *result = a - b; break;
        case OP_MUL:   *result = a * b; break;
        case OP_DIV:
            if (b == 0.0) {
                fprintf(stderr, "Error: Division by zero.\n");
                return 0;
            }
            *result = a / b;
            break;
        case OP_POW:
            *result = pow(a, b);
            if (errno == EDOM || errno == ERANGE) {
                fprintf(stderr, "Error: Power operation is outside the supported range.\n");
                return 0;
            }
            break;
        case OP_SQRT:
            if (a < 0.0) {
                fprintf(stderr, "Error: Cannot calculate the square root of a negative number.\n");
                return 0;
            }
            *result = sqrt(a);
            break;
        case OP_ROUND: *result = round(a); break;
        case OP_CEIL:  *result = ceil(a); break;
        case OP_FLOOR: *result = floor(a); break;
    }

    if (!isfinite(*result)) {
        fprintf(stderr, "Error: Result is outside the supported numeric range.\n");
        return 0;
    }
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || strcmp(argv[1], "help") == 0) {
        if (argc < 2) fprintf(stderr, "Tip: Run 'acalc help' for usage.\n\n");
        show_help();
        return argc < 2 ? 1 : 0;
    }

    if (strcmp(argv[1], "history") == 0) {
        if (argc == 2) return show_history(0);
        if (argc == 3 && strcmp(argv[2], "clear") == 0) return show_history(1);
        fprintf(stderr, "Usage: acalc history [clear]\n");
        return 1;
    }

    const char *command = argv[1];
    Operation op;
    int needs_two = 1;

    if      (strcmp(command, "add") == 0) op = OP_ADD;
    else if (strcmp(command, "sub") == 0) op = OP_SUB;
    else if (strcmp(command, "mul") == 0) op = OP_MUL;
    else if (strcmp(command, "div") == 0) op = OP_DIV;
    else if (strcmp(command, "pow") == 0) op = OP_POW;
    else if (strcmp(command, "sqrt") == 0) { op = OP_SQRT; needs_two = 0; }
    else if (strcmp(command, "round") == 0) { op = OP_ROUND; needs_two = 0; }
    else if (strcmp(command, "ceil") == 0) { op = OP_CEIL; needs_two = 0; }
    else if (strcmp(command, "floor") == 0) { op = OP_FLOOR; needs_two = 0; }
    else {
        fprintf(stderr, "Error: Unknown operation '%s'. Run 'acalc help'.\n", command);
        return 1;
    }

    int expected_argc = needs_two ? 4 : 3;
    if (argc != expected_argc) {
        fprintf(stderr, "Error: '%s' requires %d number%s.\n", command,
                needs_two ? 2 : 1, needs_two ? "s" : "");
        fprintf(stderr, "Run 'acalc help' for usage.\n");
        return 1;
    }

    double a, b = 0.0, result;
    if (!parse_number(argv[2], &a)) {
        fprintf(stderr, "Error: '%s' is not a valid finite number.\n", argv[2]);
        return 1;
    }
    if (needs_two && !parse_number(argv[3], &b)) {
        fprintf(stderr, "Error: '%s' is not a valid finite number.\n", argv[3]);
        return 1;
    }

    if (!calculate(op, a, b, &result)) return 1;

    char log_entry[LOG_SIZE];
    int written;
    if (needs_two) {
        const char *symbol = op == OP_ADD ? "+" : op == OP_SUB ? "-" :
                             op == OP_MUL ? "*" : op == OP_DIV ? "/" : "^";
        printf("Result: %.4f\n", result);
        written = snprintf(log_entry, sizeof(log_entry), "%.10g %s %.10g = %.10g", a, symbol, b, result);
    } else {
        printf("Result: %.4f\n", result);
        written = snprintf(log_entry, sizeof(log_entry), "%s(%.10g) = %.10g", command, a, result);
    }

    if (written >= 0 && (size_t)written < sizeof(log_entry)) append_history(log_entry);
    else fprintf(stderr, "Warning: Calculation succeeded, but history entry was too long.\n");

    return 0;
}
