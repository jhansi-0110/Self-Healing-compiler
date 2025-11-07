#include "semantic.h"
#include "../error/error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SymbolTable *global_scope = NULL;
SymbolTable *current_scope = NULL;

void init_semantic_analysis() {
    global_scope = create_scope(NULL);
    current_scope = global_scope;
}

SymbolTable* create_scope(SymbolTable *parent) {
    SymbolTable *scope = (SymbolTable*)malloc(sizeof(SymbolTable));
    scope->head = NULL;
    scope->parent = parent;
    return scope;
}

void enter_scope() {
    current_scope = create_scope(current_scope);
}

void exit_scope() {
    if (current_scope && current_scope->parent) {
        SymbolTable *old = current_scope;
        current_scope = current_scope->parent;
        free_symbol_table(old);
    }
}

void add_symbol(const char *name, DataType type, int line) {
    // Check for redeclaration in current scope
    SymbolEntry *curr = current_scope->head;
    while (curr) {
        if (strcmp(curr->name, name) == 0) {
            report_error(ERROR_REDECLARED, line, 0, 
                        "Variable '%s' redeclared (previously declared at line %d)", 
                        name, curr->line);
            return;
        }
        curr = curr->next;
    }
    
    SymbolEntry *entry = (SymbolEntry*)malloc(sizeof(SymbolEntry));
    entry->name = strdup(name);
    entry->type = type;
    entry->line = line;
    entry->is_initialized = 0;
    entry->next = current_scope->head;
    current_scope->head = entry;
}

SymbolEntry* lookup_symbol(const char *name) {
    SymbolTable *scope = current_scope;
    while (scope) {
        SymbolEntry *entry = scope->head;
        while (entry) {
            if (strcmp(entry->name, name) == 0) {
                return entry;
            }
            entry = entry->next;
        }
        scope = scope->parent;
    }
    return NULL;
}

DataType check_expression(ASTNode *node) {
    if (!node) return TYPE_UNKNOWN;
    
    switch (node->type) {
        case NODE_LITERAL:
            // Simple heuristic: if contains '.', it's float, else int
            if (node->value && strchr(node->value, '.')) {
                node->data_type = TYPE_FLOAT;
                return TYPE_FLOAT;
            }
            node->data_type = TYPE_INT;
            return TYPE_INT;
            
        case NODE_IDENTIFIER: {
            SymbolEntry *entry = lookup_symbol(node->value);
            if (!entry) {
                report_error(ERROR_UNDECLARED, node->line, node->column,
                           "Undeclared variable '%s'", node->value);
                return TYPE_UNKNOWN;
            }
            if (!entry->is_initialized) {
                report_warning(node->line, node->column,
                             "Variable '%s' used before initialization", node->value);
            }
            node->data_type = entry->type;
            return entry->type;
        }
        
        case NODE_BINOP: {
            if (node->child_count < 2) return TYPE_UNKNOWN;
            
            DataType left_type = check_expression(node->children[0]);
            DataType right_type = check_expression(node->children[1]);
            
            if (left_type == TYPE_UNKNOWN || right_type == TYPE_UNKNOWN) {
                return TYPE_UNKNOWN;
            }
            
            if (left_type != right_type) {
                report_warning(node->line, node->column,
                             "Type mismatch in binary operation: %d vs %d",
                             left_type, right_type);
            }
            
            // Result type is the "larger" type
            DataType result = (left_type == TYPE_FLOAT || right_type == TYPE_FLOAT) 
                            ? TYPE_FLOAT : TYPE_INT;
            node->data_type = result;
            return result;
        }
        
        case NODE_CALL:
            return TYPE_INT; // Simplified
            
        default:
            return TYPE_UNKNOWN;
    }
}

static void check_statement(ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_DECLARATION: {
            if (node->child_count >= 1) {
                ASTNode *id_node = node->children[0];
                if (id_node && id_node->value) {
                    DataType var_type = TYPE_INT; // Default to int
                    if (node->value) {
                        if (strcmp(node->value, "int") == 0) var_type = TYPE_INT;
                        else if (strcmp(node->value, "float") == 0) var_type = TYPE_FLOAT;
                    }
                    
                    add_symbol(id_node->value, var_type, node->line);
                    
                    if (node->child_count >= 2) {
                        DataType expr_type = check_expression(node->children[1]);
                        if (var_type != TYPE_UNKNOWN && expr_type != TYPE_UNKNOWN 
                            && var_type != expr_type) {
                            report_warning(node->line, node->column,
                                         "Type mismatch in declaration");
                        }
                        
                        SymbolEntry *entry = lookup_symbol(id_node->value);
                        if (entry) entry->is_initialized = 1;
                    }
                }
            }
            break;
        }
        
        case NODE_ASSIGNMENT: {
            if (node->child_count >= 2) {
                ASTNode *id_node = node->children[0];
                if (id_node && id_node->value) {
                    SymbolEntry *entry = lookup_symbol(id_node->value);
                    if (!entry) {
                        report_error(ERROR_UNDECLARED, node->line, node->column,
                                   "Assignment to undeclared variable '%s'", id_node->value);
                    } else {
                        DataType expr_type = check_expression(node->children[1]);
                        if (entry->type != TYPE_UNKNOWN && expr_type != TYPE_UNKNOWN 
                            && entry->type != expr_type) {
                            report_warning(node->line, node->column,
                                         "Type mismatch in assignment");
                        }
                        entry->is_initialized = 1;
                    }
                }
            }
            break;
        }
        
        case NODE_RETURN:
            if (node->child_count > 0) {
                check_expression(node->children[0]);
            }
            break;
            
        case NODE_IF:
        case NODE_WHILE:
            if (node->child_count > 0) {
                check_expression(node->children[0]);
            }
            if (node->child_count > 1) {
                check_statement(node->children[1]);
            }
            if (node->child_count > 2) {
                check_statement(node->children[2]);
            }
            break;
            
        case NODE_BLOCK:
            enter_scope();
            for (int i = 0; i < node->child_count; i++) {
                check_statement(node->children[i]);
            }
            exit_scope();
            break;
            
        case NODE_EXPR_STMT:
            if (node->child_count > 0) {
                check_expression(node->children[0]);
            }
            break;
            
        default:
            for (int i = 0; i < node->child_count; i++) {
                check_statement(node->children[i]);
            }
            break;
    }
}

int semantic_check(ASTNode *root) {
    if (!root) return 0;
    
    if (root->type == NODE_PROGRAM) {
        for (int i = 0; i < root->child_count; i++) {
            check_statement(root->children[i]);
        }
    } else {
        check_statement(root);
    }
    
    return !has_errors();
}

void free_symbol_table(SymbolTable *table) {
    if (!table) return;
    
    SymbolEntry *curr = table->head;
    while (curr) {
        SymbolEntry *next = curr->next;
        free(curr->name);
        free(curr);
        curr = next;
    }
    free(table);
}