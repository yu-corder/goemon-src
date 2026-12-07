#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "symbol.h"

Funcion *function_table;

int function_table_capacity;

void init_function_table(void) {
    function_table_capacity = 4;
    function_table = malloc(sizeof(Funcion) * 4);

    if (function_table == NULL) {
        fprintf(stderr,
            "Runtime Error: Failed to allocate function table\n");
        exit(1);
    }

    for (int i = 0; i < function_table_capacity; i++) {
        function_table[i].function_count_capacity = 64;

        int *address = malloc(sizeof(int) * 64);
        if (address == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table address\n");
            exit(1);
        }
        function_table[i].address = address;

        int *param_count = malloc(sizeof(int) * function_table[i].function_count_capacity);
        if (param_count == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table param count\n");
            exit(1);
        }
        function_table[i].param_count = param_count;

        TypeKind *type = malloc(sizeof(TypeKind) * function_table[i].function_count_capacity);
        if (type == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table param type\n");
            exit(1);
        }
        function_table[i].type = type;

        char **name = malloc(sizeof(char *) * function_table[i].function_count_capacity);
        if (name == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table name\n");
            exit(1);
        }
        function_table[i].name = name;

        Params *params = malloc(sizeof(Params) * function_table[i].function_count_capacity);
        if (params == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table params\n");
            exit(1);
        }
        function_table[i].params = params;

        function_table[i].function_count = 0;
    }
}

void make_function_bigger(void) {
    int old_capacity = function_table_capacity;
    int new_capacity = function_table_capacity * 2;
    Funcion *new_function_table = realloc(function_table, sizeof(Funcion) * new_capacity);

    if (new_function_table ==  NULL) {
        fprintf(stderr,
            "Runtime Error: Failed to resize function table\n");
        exit(1);
    }

    function_table = new_function_table;

    for (int i = old_capacity; i < new_capacity; i++) {
        function_table[i].function_count_capacity = 64;

        int *address = malloc(sizeof(int) * 64);
        if (address == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table address\n");
            exit(1);
        }
        function_table[i].address = address;

        int *param_count = malloc(sizeof(int) * function_table[i].function_count_capacity);
        if (param_count == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table param count\n");
            exit(1);
        }
        function_table[i].param_count = param_count;

        TypeKind *type = malloc(sizeof(TypeKind) * function_table[i].function_count_capacity);
        if (type == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table param type\n");
            exit(1);
        }
        function_table[i].type = type;

        char **name = malloc(sizeof(char *) * function_table[i].function_count_capacity);
        if (name == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table name\n");
            exit(1);
        }
        function_table[i].name = name;

        Params *params = malloc(sizeof(Params) * function_table[i].function_count_capacity);
        if (params == NULL) {
            fprintf(stderr,
                "Runtime Error: Failed to allocate function table params\n");
            exit(1);
        }
        function_table[i].params = params;

        function_table[i].function_count = 0;

    }

    function_table_capacity = new_capacity;
    
}

void free_all_function_table(void) {
    for (int i = 0; i < function_table_capacity; i++) {
        for (int j = 0; j < function_table[i].function_count; j++) {
            free(function_table[i].name[j]);
            if (1 <= function_table[i].param_count[j]) {
                for (int k = 0; k < function_table[i].params[j].param_count; k++) {
                    free(function_table[i].params[j].name[k]);
                }
                free(function_table[i].params[j].len);
                free(function_table[i].params[j].type);
                free(function_table[i].params[j].name);
            }
        }
        free(function_table[i].address);
        free(function_table[i].param_count);
        free(function_table[i].type);
        free(function_table[i].name);
        free(function_table[i].params);
    }

    free(function_table);
    function_table = NULL;
    function_table_capacity = 0;
}

FuncionParamsInfo find_function_params(char *name, int depth) {
    FuncionParamsInfo var;
    var.found = false;
    var.address = -1;
    var.param_count = 0;

    for (int i = depth + 1; i >= 0; i--) {
        for (int j = 0; j < function_table[i].function_count; j++) {
            if (strcmp(function_table[i].name[j], name) == 0) {
                var.found = true;
                var.depth = i;
                var.param_count = function_table[i].params[j].param_count;
                var.params = function_table[i].params[j].name;
                var.type = function_table[i].params[j].type;
                var.len = function_table[i].params[j].len;
                return var;
            }
        }
    }

    return var;
}

FuncionInfo find_function(char *name, int depth) {
    FuncionInfo var;
    var.found = false;
    var.address = -1;

    for (int i = depth + 1; i >= 0; i--) {
        for (int j = 0; j < function_table[i].function_count; j++) {
            if (strcmp(function_table[i].name[j], name) == 0) {
                var.found = true;
                var.address = function_table[i].address[j];
                var.depth = i;
                var.type = function_table[i].type[j];
                var.param_count = function_table[i].param_count[j];
                return var;
            }
        }
    }

    return var;
}

void insert_function(char *name, Node *params, int address, int depth, TypeKind type, int len) {
    if (depth < 0) {
        fprintf(stderr, "Runtime Error: Invalid function depth\n");
        exit(1);
    }

    while (depth >= function_table_capacity) {
        make_function_bigger();
    }

    int current_idx = function_table[depth].function_count;
    int current_capacity = function_table[depth].function_count_capacity;

    if (current_idx >= current_capacity) {
        int new_capacity = current_capacity * 2;

        int *new_address = realloc(
            function_table[depth].address,
            sizeof(int) * new_capacity
        );

        if (new_address == NULL) {
           fprintf(stderr, "Runtime Error: Failed to resize function addresses\n");
            exit(1); 
        }
        function_table[depth].address = new_address;

        int *new_param_count = realloc(
            function_table[depth].param_count,
            sizeof(int) * new_capacity
        );

        if (new_param_count == NULL) {
            fprintf(stderr, "Runtime Error: Failed to resize function param_count\n");
            exit(1);
        }
        function_table[depth].param_count = new_param_count;

        TypeKind *new_type = realloc(
            function_table[depth].type,
            sizeof(TypeKind) * new_capacity
        );

        if (new_type == NULL) {
            fprintf(stderr, "Runtime Error: Failed to resize function type\n");
            exit(1);
        }
        function_table[depth].type = new_type;

        char **new_name = realloc(
            function_table[depth].name,
            sizeof(char *) * new_capacity
        );

        if (new_name == NULL) {
            fprintf(stderr, "Runtime Error: Failed to resize function name\n");
            exit(1);
        }
        function_table[depth].name = new_name;

        Params *new_params = realloc(
            function_table[depth].params,
            sizeof(Params) * new_capacity
        );

        if (new_params == NULL) {
            fprintf(stderr, "Runtime Error: Failed to resize function params\n");
            exit(1);
        }
        function_table[depth].params = new_params;

        function_table[depth].function_count_capacity = new_capacity;
    }
    

    for (int i = 0; i < function_table[depth].function_count; i++) {
        if (strcmp(function_table[depth].name[i], name) == 0) {
            fprintf(stderr, "Duplicate function: %s\n", name);
            exit(1);
        }
    }

    function_table[depth].name[current_idx] = malloc(len + 1);
    if (function_table[depth].name[current_idx] == NULL) {
        fprintf(stderr, "Failed to allocate function name\n");
        exit(1);
    }

    strcpy(function_table[depth].name[current_idx], name);

    function_table[depth].address[current_idx] = address;
    function_table[depth].function_count++;
    function_table[depth].type[current_idx] = type;
    function_table[depth].param_count[current_idx] = 0;
    function_table[depth].params[current_idx] = (Params){0};

    if (params != NULL) {
        Node *p_tmp = params;
        Node *p = params;
        int param_count = 0;
        while (p_tmp) {
            if (p_tmp->lhs == NULL) {
                fprintf(stderr, "Parameter '%s' requires an explicit type declaration.\n", p_tmp->name);
                exit(1);
            }
            param_count++;
            p_tmp = p_tmp->next;
        }

        function_table[depth].params[current_idx].name = malloc(sizeof(char *) * param_count);
        if (function_table[depth].params[current_idx].name == NULL) {
            fprintf(stderr, "Failed to allocate parameter names\n");
            exit(1);
        }

        function_table[depth].params[current_idx].type = malloc(sizeof(TypeKind) * param_count);
        if (function_table[depth].params[current_idx].type == NULL) {
            fprintf(stderr, "Failed to allocate type\n");
            exit(1);
        }

        function_table[depth].params[current_idx].len = malloc(sizeof(int) * param_count);
        if (function_table[depth].params[current_idx].len == NULL) {
            fprintf(stderr, "Failed to allocate len\n");
            exit(1);
        }

        function_table[depth].params[current_idx].param_count = param_count;

        param_count = 0;
        while (p) {
            function_table[depth].params[current_idx].len[param_count] = p->lhs->len;
            function_table[depth].params[current_idx].type[param_count] = p->type;

            function_table[depth].params[current_idx].name[param_count] = malloc(p->lhs->len + 1);
            if (function_table[depth].params[current_idx].name[param_count] == NULL) {
                fprintf(stderr, "Failed to allocate parameter name\n");
                exit(1);
            }

            strcpy(function_table[depth].params[current_idx].name[param_count], p->lhs->name);
            param_count++;
            p = p->next;
        }
        function_table[depth].param_count[current_idx] = param_count;
    }

}
