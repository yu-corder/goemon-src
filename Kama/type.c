#include <stdio.h>
#include <stdlib.h>

#include "type.h"
#include "symbol.h"
#include "resolver.h"
#include "debug.h"
#include "local_variable.h"
#include "ast.h"

static TypeKind type_check();

static void type_check_program(Node *program) {
    while(program) {
        type_check(program);
        program = program->next;
    }

}

static TypeKind element_type(TypeKind array_type) {
    switch(array_type) {
        case TY_INT_ARRAY: return TY_INT;
        case TY_STRING_ARRAY: return TY_STRING;
        case TY_BOOL_ARRAY: return TY_BOOL;
        default: return TY_VOID;
    }
}

void type_check_program_entry(Node *program) {
    type_check_program(program);
    free_all_function_table();
    free_all_local_scopes();
}

static void type_check_params(Node *params) {
    Node *p = params;
    while (p != NULL) {
        if (type_check(p) != p->param_type) {
            fprintf(stderr,
                "Expected: %s\n", type_name(p->param_type));
            exit(1);
        }
        p = p->next;
    }
    
}

static TypeKind type_check_expression(Node* node) {
    TypeKind lhs = type_check(node->lhs);
    TypeKind rhs = type_check(node->rhs);

    node->type = TY_INT;
    if (lhs != TY_INT || rhs != TY_INT) {
        fprintf(stderr,
            "Expected: %s\n", type_name(node->type));
        exit(1);
    }

    return TY_INT;
}

static TypeKind type_check_comparison(Node* node) {
    TypeKind lhs = type_check(node->lhs);
    TypeKind rhs = type_check(node->rhs);

    if (lhs != TY_INT || rhs != TY_INT) {
        fprintf(stderr,
            "Expected: %s\n", type_name(TY_INT));
        exit(1);
    }

    node->type = TY_BOOL;
    return TY_BOOL;
}

static TypeKind type_check_equality(Node* node) {
    TypeKind lhs = type_check(node->lhs);
    TypeKind rhs = type_check(node->rhs);

    if (lhs != rhs) {
        fprintf(stderr,
            "Equality operator requires same types but got %s and %s\n",
            type_name(lhs), type_name(rhs));
        exit(1);
    }

    if (lhs != TY_INT && lhs != TY_BOOL) {
        fprintf(stderr,
            "Equality operator does not support %s\n",
            type_name(lhs));
        exit(1);
    }

    node->type = TY_BOOL;
    return TY_BOOL;
}

static bool type_check_return(Node* node, TypeKind kind) {
    bool has_return = false;
    while (node) {
        switch (node->kind) {
            case ND_IF: {
                type_check_return(node->body, kind);
                if (node->else_stmt) {
                    type_check_return(node->else_stmt, kind);
                }
                break;
            }
            case ND_WHILE: {
                type_check_return(node->body, kind);
                break;
            }
            case ND_FOR: {
                type_check_return(node->body, kind);
                break;
            }
            case ND_RET: {
                if (node->lhs == NULL) {
                    if (kind != TY_VOID) {
                        fprintf(stderr,
                            "Expected: %s\n", type_name(kind));
                        exit(1);
                    }
                    break;
                }

                TypeKind lhs = type_check(node->lhs);
                if (lhs != kind) {
                    fprintf(stderr,
                        "Expected: %s\n", type_name(kind));
                    exit(1);
                }
                has_return = true;
                break;
            }
            default:
                break;
        }
        node = node->next;
    }
    return has_return;
}

static TypeKind type_check(Node* node) {
    if (node == NULL) return TY_VOID;
    switch (node->kind) {
        case ND_NUM: {
            return TY_INT;
        }
        case ND_STR: {
            return TY_STRING;
        }
        case ND_BOOL: {
            return TY_BOOL;
        }
        case ND_VAR_DECL: {
            if (node->rhs == NULL) {
                return TY_VOID;
            }

            TypeKind rhs = type_check(node->rhs);
            
            if (rhs != node->type) {
                fprintf(stderr,
                    "Expected: %s\n", type_name(node->type));
                exit(1);
            }

            return TY_VOID;
        }
        case ND_ASSIGN: {
            TypeKind rhs = type_check(node->rhs);
            if (rhs != node->lhs->type) {
                fprintf(stderr,
                    "Expected: %s\n", type_name(node->lhs->type));
                exit(1);
            }

            return TY_VOID;
        }
        case ND_ARRAY_DECL: {
            return node->type;
        }
        case ND_ASSIGN_ARRAY: {
            TypeKind lhs = element_type(type_check(node->lhs));
            TypeKind rhs = type_check(node->rhs);

            if (lhs != rhs) {
                fprintf(stderr,
                    "Expected: %s\n", type_name(lhs));
                exit(1);
            }
            return TY_VOID;
        }
        case ND_ARRAY_STORE: {
            if (type_check(node->rhs) != TY_INT) {
                fprintf(stderr,
                    "Expected: INT\n");
                exit(1);
            }
            return node->type;   
        }
        case ND_ARRAY: {
            TypeKind elem = element_type(node->type);
            if (elem != TY_VOID) {
                node->type = elem;
            }
            return node->type;
        }
        case ND_VAR: {
            return node->type;
        }
        case ND_PRINT: {
            TypeKind type = type_check(node->lhs);
            if (type == TY_VOID) {
                fprintf(stderr, "Cannot print a VOID value\n");
                exit(1);
            }
            return TY_VOID;
        }
        case ND_ADD: {
            return type_check_expression(node);
        }
        case ND_MINUS: {
            return type_check_expression(node);
        }
        case ND_MUL: {
            return type_check_expression(node);
        }
        case ND_MOD: {
            return type_check_expression(node);
        }
        case ND_DIV: {
            return type_check_expression(node);
        }
        case ND_LT: {
            return type_check_comparison(node);
        }
        case ND_LE: {
            return type_check_comparison(node);
        }
        case ND_GT: {
            return type_check_comparison(node);
        }
        case ND_GE: {
            return type_check_comparison(node);
        }
        case ND_EQ: {
            return type_check_equality(node);
        }
        case ND_NE: {
            return type_check_equality(node);
        }
        case ND_INC: {
            if (node->lhs->type != TY_INT) {
                fprintf(stderr,
                    "Increment operator requires INT but got %s\n",
                    type_name(node->lhs->type));
                exit(1);
            }
            return TY_VOID;
        }
        case ND_IF: {
            enter_scope();
            if (type_check(node->condition) != TY_BOOL) {
                fprintf(stderr,
                    "Expected: BOOL\n");
                exit(1);
            }
            type_check_program(node->body);
            if (node->else_stmt) {
                type_check_program(node->else_stmt);
            }
            leave_scope();
            return TY_VOID;
        }
        case ND_WHILE: {
            enter_scope();
            if (type_check(node->condition) != TY_BOOL) {
                fprintf(stderr,
                    "Expected: BOOL\n");
                exit(1);
            }
            type_check_program(node->body);
            leave_scope();
            return TY_VOID;
        }
        case ND_FOR: {
            enter_scope();
            type_check(node->init);
            if (type_check(node->condition) != TY_BOOL) {
                fprintf(stderr,
                    "Expected: BOOL\n");
                exit(1);
            }
            type_check(node->update);
            type_check_program(node->body);
            leave_scope();
            return TY_VOID;
        }
        case ND_FUNCTION: {
            enter_scope();
            bool has_return = type_check_return(node->body, node->type);
            if (node->type != TY_VOID && !has_return) {
                fprintf(stderr,
                    "Expected return statement for function returning %s\n",
                    type_name(node->type));
                exit(1);
            }
            type_check_program(node->body);
            leave_scope();
            return node->type;
        }
        case ND_CALL: {
            type_check_params(node->params);
            return node->type;
        }
        case ND_RET: {
            return type_check(node->lhs);
        }
        default: 
        // TODO: implement type check
            return TY_VOID;
    }
}
