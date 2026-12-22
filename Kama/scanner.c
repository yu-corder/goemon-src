#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scanner.h"
#include "debug.h"

Token *tokens;
int token_capacity;

int line = 1;
int token_count = 0;

static void init_tokens(void) {
    token_count = 0;
    token_capacity = INITIAL_TOKEN_CAPACITY;
    tokens = calloc(token_capacity, sizeof(Token));

    if (tokens == NULL) {
        fprintf(stderr, "Failed to allocate tokens\n");
        exit(1);
    }
}

static void make_bigger(void) {
    int old_capacity = token_capacity;
    int new_capacity = old_capacity * 2;
    Token *new_tokens = realloc(tokens, sizeof(Token) * new_capacity);

    if (new_tokens ==  NULL) {
        fprintf(stderr,
            "Runtime Error: Failed to resize tokens\n");
        exit(1);
    }

    tokens = new_tokens;
    memset(
        &tokens[old_capacity],
        0,
        sizeof(Token) * (new_capacity - old_capacity)
    );

    token_capacity = new_capacity;
}

void free_all_tokens(void) {
    for (int i = 0; i < token_count; i++) {
        free(tokens[i].str);
        tokens[i].str = NULL;
    }

    free(tokens);
    tokens = NULL;
    token_count = 0;
    token_capacity = 0;
}

static void ensure_token_capacity(void) {
    token_count++;
    while (token_count >= token_capacity) {
        make_bigger();
    } 
}

static char *scan_token(char *p, TokenKind kind, int length) {
    tokens[token_count].kind = kind;
    tokens[token_count].line = line;
    ensure_token_capacity();
    return p + length;
}

static char *scan_bool_token(char *p, int length, bool bool_val) {
    tokens[token_count].kind = TK_BOOL;
    tokens[token_count].bool_val = bool_val;
    tokens[token_count].line = line;
    ensure_token_capacity();
    return p + length;
}

void tokenize (char *p) {
    init_tokens();
    while(*p) {
        if (*p == '\n') {
            p++;
            line++;
            continue;
        }

        if (isspace(*p)) { p++; continue;}

        if (isdigit(*p)) {
            tokens[token_count].kind = TK_NUMBER;
            tokens[token_count].val = strtol(p, &p, 10);
            tokens[token_count].line = line;
            ensure_token_capacity();
            continue;
        }

        if (strncmp(p, "halt", 4) == 0 && (isspace(p[4]) || p[4] == '\0')) {
            p = scan_token(p, TK_HALT, 4);
            continue;
        }

        if (strncmp(p, "print", 5) == 0 && (isspace(p[5]) || p[5] == '\0')) {
            p = scan_token(p, TK_PRINT, 5);
            continue;
        }

        if (strncmp(p, "if", 2) == 0 && (isspace(p[2]) || p[2] == '\0' || p[2] == '(')) {
            p = scan_token(p, TK_IF, 2);
            continue;
        }

        if (strncmp(p, "else", 4) == 0 && (isspace(p[4]) || p[4] == '\0' || p[4] == '{')) {
            p = scan_token(p, TK_ELSE, 4);
            continue;
        }

        if (strncmp(p, "while", 5) == 0 && (isspace(p[5]) || p[5] == '\0' || p[5] == '(')) {
            p = scan_token(p, TK_WHILE, 5);
            continue;
        }

        if (strncmp(p, "break", 5) == 0 && (isspace(p[5]) || p[5] == '\0' || p[5] == ';')) {
            p = scan_token(p, TK_BREAK, 5);
            continue;
        }

        if (strncmp(p, "continue", 8) == 0 && (isspace(p[8]) || p[8] == '\0' || p[8] == ';')) {
            p = scan_token(p, TK_CONTINUE, 8);
            continue;
        }

        if (strncmp(p, "for", 3) == 0 && (isspace(p[3]) || p[3] == '\0' || p[3] == '(')) {
            p = scan_token(p, TK_FOR, 3);
            continue;
        }

        if (strncmp(p, "function", 8) == 0 && (isspace(p[8]) || p[8] == '\0')) {
            p = scan_token(p, TK_FUNCTION, 8);
            continue;
        }

        if (strncmp(p, "return", 6) == 0 && (isspace(p[6]) || p[6] == '\0' || p[6] == ';' || p[6] == '(')) {
            p = scan_token(p, TK_RET, 6);
            continue;
        }

        if (strncmp(p, "int", 3) == 0 && (isspace(p[3]) || p[3] == '\0' || p[3] == '[')) {
            p += 3;
            tokens[token_count].line = line;
            while (isspace(*p)) {
                p++;
            }

            if (*p == '[') {
                p++;
                if (isdigit(*p)) {
                    tokens[token_count].length = strtol(p, &p, 10);
                }
                if (*p == ']') p++;
                tokens[token_count].type = TY_INT_ARRAY;
                tokens[token_count].kind = TK_ARRAY;
            } else {
                tokens[token_count].kind = TK_INT;
            }
            ensure_token_capacity();
            continue;
        }

        if (strncmp(p, "void", 4) == 0 && (isspace(p[4]) || p[4] == '\0')) {
            p = scan_token(p, TK_VOID, 4);
            continue;
        }

        if (strncmp(p, "str", 3) == 0 && (isspace(p[3]) || p[3] == '\0' || p[3] == '[')) {
            p += 3;
            tokens[token_count].line = line;
            

            while (isspace(*p)) {
                p++;
            }

            if (*p == '[') {
                p++;
                if (isdigit(*p)) {
                    tokens[token_count].length = strtol(p, &p, 10);
                }
                if (*p == ']') p++;
                tokens[token_count].type = TY_STRING_ARRAY;
                tokens[token_count].kind = TK_ARRAY;
            } else {
                tokens[token_count].kind = TK_STRING_TYPE;
            }
            ensure_token_capacity();
            continue;
        }

        if (strncmp(p, "bool", 4) == 0 && (isspace(p[4]) || p[4] == '\0' || p[4] == '[')) {
            p += 4;
            tokens[token_count].line = line;

            while (isspace(*p)) {
                p++;
            }

            if (*p == '[') {
                p++;
                if (isdigit(*p)) {
                    tokens[token_count].length = strtol(p, &p, 10);
                }
                if (*p == ']') p++;
                tokens[token_count].type = TY_BOOL_ARRAY;
                tokens[token_count].kind = TK_ARRAY;
            } else {
                tokens[token_count].kind = TK_BOOL_TYPE;
            }
            ensure_token_capacity();
            continue;
        }

        if (strncmp(p, "true", 4) == 0 && (isspace(p[4]) || p[4] == '\0' || p[4] == ';' || p[4] == ')' || p[4] == ',' || p[4] == '=' || p[4] == '!')) {
            p = scan_bool_token(p, 4, true);
            continue;
        }

        if (strncmp(p, "false", 5) == 0 && (isspace(p[5]) || p[5] == '\0' || p[5] == ';' || p[5] == ')' || p[5] == ',' || p[5] == '=' || p[5] == '!')) {
            p = scan_bool_token(p, 5, false);
            continue;
        }

        if (*p == '(') {
            p = scan_token(p, TK_LPAREN, 1);
            continue;
        }

        if (*p == ')') {
            p = scan_token(p, TK_RPAREN, 1);
            continue;
        }

        if (*p == ',') {
            p = scan_token(p, TK_COMMA, 1);
            continue;
        }

        if (*p == '{') {
            p = scan_token(p, TK_LBRACE, 1);
            continue;
        }

        if (*p == '}') {
            p = scan_token(p, TK_RBRACE, 1);
            continue;
        }

        if (*p == '+') {
            p++;
            if (*p == '+') {
                p = scan_token(p, TK_INC, 1);
            } else {
                p = scan_token(p, TK_PLUS, 0);
            }
            continue;
        }

        if (*p == '-') {
            p = scan_token(p, TK_MINUS, 1);
            continue;
        }

        if (*p == '*') {
            p = scan_token(p, TK_MUL, 1);
            continue;
        }

        if (*p == '/') {
            p = scan_token(p, TK_DIV, 1);
            continue;
        }

        if (*p == '%') {
            p = scan_token(p, TK_MOD, 1);
            continue;
        }

        if (*p == ';') {
            p = scan_token(p, TK_SEMI, 1);
            continue;
        }

        if (*p == '<') {
            p++;
            if (*p == '=') {
                p = scan_token(p, TK_LE, 1);
            } else {
                p = scan_token(p, TK_LT, 0);
            }
            continue;
        }

        if (*p == '>') {
            p++;
            if (*p == '=') {
                p = scan_token(p, TK_GE, 1);
            } else {
                p = scan_token(p, TK_GT, 0);
            }
            continue;
        }

        if (*p == '[') {
            p = scan_token(p, TK_LBRACKET, 1);
            continue;
        }

        if (*p == ']') {
            p = scan_token(p, TK_RBRACKET, 1);
            continue;
        }

        if (*p == '"') {
            p++;
            int len = 0;
            char *start = p;

            while (*p != '"' && *p != '\0') {
                if (*p == '\\' && p[1] == 'n') {
                    len++;
                    p += 2;
                    continue;
                }
                len++;
                p++;
            }
            
            if (*p != '"') {
                fprintf(stderr, "Line %d: Unterminated string literal\n", line);
                exit(1);
            }

            tokens[token_count].str = malloc(len + 1);
            if (tokens[token_count].str == NULL) {
                fprintf(stderr,
                    "Runtime Error: Failed to allocate token string\n");
                exit(1);
            }
            p = start;
            len = 0;

            while (*p != '"' && *p != '\0') {
                if (*p == '\\' && p[1] == 'n') {
                    tokens[token_count].str[len++] = '\n';
                    p += 2;
                    continue;
                }
                tokens[token_count].str[len++] = *p++;
            }
            tokens[token_count].str[len] = '\0';
            tokens[token_count].length = len;
            p = scan_token(p, TK_STRING, 1);
            continue;
        }

        if (isalpha(*p) || *p == '_') {
            int len = 0;
            while (isalnum(*p) || *p == '_') {
                len++;
                p++;
            }
            tokens[token_count].str = malloc(len + 1);
            if (tokens[token_count].str == NULL) {
                fprintf(stderr,
                    "Runtime Error: Failed to allocate token string\n");
                exit(1);
            }
            p -= len;
            len = 0;

            while (isalnum(*p) || *p == '_') {
                tokens[token_count].str[len++] = *p++;
            }
            tokens[token_count].str[len] = '\0';
            tokens[token_count].length = len;

            if (*p == ':') {
                p = scan_token(p, TK_IDENT, 0);
                p = scan_token(p, TK_COLON, 1);
            } else {
                p = scan_token(p, TK_IDENT, 0);
            }
            continue;
        }

        if (*p == '!') {
            p++;
            if (*p == '=') {
                p = scan_token(p, TK_NE, 1);
            }
            continue;
        }

        if (*p == ',') {
            p++;
            continue;
        }

        if (*p == '=') {
            p++;
            if (*p == '=') {
                p = scan_token(p, TK_EQ, 1);
            } else {
                p = scan_token(p, TK_ASSIGN, 0);
            }
            continue;
        }

        printf("Line %d: Unknown character '%c'\n", line, *p);
        exit(1);
    }
    tokens[token_count].kind = TK_EOF;
    tokens[token_count].line = line;

    if (g_debug_token) debug_token(token_count);
}
