#ifndef TYPE_H
#define TYPE_H

typedef enum {
    TY_VOID,
    TY_INT,
    TY_STRING,
    TY_BOOL,
    TY_INT_ARRAY,
    TY_BOOL_ARRAY,
    TY_STRING_ARRAY,
} TypeKind;

typedef struct Node Node;

void type_check_program_entry(Node *program);

#endif