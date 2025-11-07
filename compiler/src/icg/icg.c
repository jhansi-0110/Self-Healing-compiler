#include "icg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static TAC_OP get_tac_op(const char *op) {
    if (strcmp(op, "+") == 0) return TAC_ADD;
    if (strcmp(op, "-") == 0) return TAC_SUB;
    if (strcmp(op, "*") == 0) return TAC_MUL;
    if (strcmp(op, "/") == 0) return TAC_DIV;
    if (strcmp(op, "<") == 0) return TAC_LT;
    if (strcmp(op, ">") == 0) return TAC_GT;
    if (strcmp(op, "<=") == 0) return TAC_LE;
    if (strcmp(op, ">=") == 0) return TAC_GE;
    if (strcmp(op, "==") == 0) return TAC_EQ;
    if (strcmp(op, "!=") == 0) return TAC_NE;
    return TAC_ADD; // Default
}

TAC* gen_expr(ASTNode *node, char **result_var) {
    if (!node) {
        *result_var = NULL;
        return NULL;
    }
    
    TAC *code = NULL;
    
    switch (node->type) {
        case NODE_LITERAL:
            *result_var = strdup(node->value);
            break;
            
        case NODE_IDENTIFIER:
            *result_var = strdup(node->value);
            break;
            
        case NODE_BINOP: {
            if (node->child_count < 2) {
                *result_var = NULL;
                return NULL;
            }
            
            char *left_var = NULL;
            char *right_var = NULL;
            
            TAC *left_code = gen_expr(node->children[0], &left_var);
            TAC *right_code = gen_expr(node->children[1], &right_var);
            
            code = append_tac(left_code, right_code);
            
            if (left_var && right_var) {
                char *temp = new_temp();
                TAC_OP op = get_tac_op(node->value);
                TAC *op_tac = create_tac(op, temp, left_var, right_var);
                code = append_tac(code, op_tac);
                *result_var = temp;
            } else {
                *result_var = NULL;
            }
            
            if (left_var && strcmp(left_var, node->children[0]->value) != 0) {
                free(left_var);
            }
            if (right_var && strcmp(right_var, node->children[1]->value) != 0) {
                free(right_var);
            }
            break;
        }
        
        case NODE_CALL: {
            // Function call
            char *func_name = node->value;
            int arg_count = node->child_count;
            
            // Generate code for arguments and create param instructions
            for (int i = 0; i < arg_count; i++) {
                char *arg_var = NULL;
                TAC *arg_code = gen_expr(node->children[i], &arg_var);
                code = append_tac(code, arg_code);
                if (arg_var) {
                    code = append_tac(code, create_tac(TAC_PARAM, arg_var, NULL, NULL));
                }
            }
            
            // Create call instruction
            char *temp = new_temp();
            char arg_count_str[16];
            snprintf(arg_count_str, sizeof(arg_count_str), "%d", arg_count);
            code = append_tac(code, create_tac(TAC_CALL, temp, func_name, arg_count_str));
            *result_var = temp;
            break;
        }
        
        default:
            *result_var = NULL;
            break;
    }
    
    return code;
}

TAC* gen_stmt(ASTNode *node) {
    if (!node) return NULL;
    
    TAC *code = NULL;
    
    switch (node->type) {
        case NODE_DECLARATION: {
            if (node->child_count >= 2) {
                char *var_name = node->children[0]->value;
                char *expr_var = NULL;
                TAC *expr_code = gen_expr(node->children[1], &expr_var);
                
                code = expr_code;
                if (expr_var) {
                    code = append_tac(code, create_tac(TAC_ASSIGN, var_name, expr_var, NULL));
                    if (strcmp(expr_var, node->children[1]->value) != 0) {
                        free(expr_var);
                    }
                }
            }
            break;
        }
        
        case NODE_ASSIGNMENT: {
            if (node->child_count >= 2) {
                char *var_name = node->children[0]->value;
                char *expr_var = NULL;
                TAC *expr_code = gen_expr(node->children[1], &expr_var);
                
                code = expr_code;
                if (expr_var) {
                    code = append_tac(code, create_tac(TAC_ASSIGN, var_name, expr_var, NULL));
                    if (strcmp(expr_var, node->children[1]->value) != 0) {
                        free(expr_var);
                    }
                }
            }
            break;
        }
        
        case NODE_RETURN: {
            if (node->child_count > 0) {
                char *expr_var = NULL;
                TAC *expr_code = gen_expr(node->children[0], &expr_var);
                code = expr_code;
                code = append_tac(code, create_tac(TAC_RETURN, expr_var, NULL, NULL));
            } else {
                code = create_tac(TAC_RETURN, NULL, NULL, NULL);
            }
            break;
        }
        
        case NODE_IF: {
            char *cond_var = NULL;
            TAC *cond_code = gen_expr(node->children[0], &cond_var);
            
            char *else_label = new_label();
            char *end_label = new_label();
            
            code = cond_code;
            code = append_tac(code, create_tac(TAC_IF_FALSE, else_label, cond_var, NULL));
            
            // Then branch
            if (node->child_count > 1) {
                code = append_tac(code, gen_stmt(node->children[1]));
            }
            code = append_tac(code, create_tac(TAC_GOTO, end_label, NULL, NULL));
            
            // Else branch
            code = append_tac(code, create_tac(TAC_LABEL, else_label, NULL, NULL));
            if (node->child_count > 2) {
                code = append_tac(code, gen_stmt(node->children[2]));
            }
            
            // End label
            code = append_tac(code, create_tac(TAC_LABEL, end_label, NULL, NULL));
            break;
        }
        
        case NODE_WHILE: {
            char *start_label = new_label();
            char *end_label = new_label();
            
            code = create_tac(TAC_LABEL, start_label, NULL, NULL);
            
            char *cond_var = NULL;
            TAC *cond_code = gen_expr(node->children[0], &cond_var);
            code = append_tac(code, cond_code);
            code = append_tac(code, create_tac(TAC_IF_FALSE, end_label, cond_var, NULL));
            
            // Loop body
            if (node->child_count > 1) {
                code = append_tac(code, gen_stmt(node->children[1]));
            }
            
            code = append_tac(code, create_tac(TAC_GOTO, start_label, NULL, NULL));
            code = append_tac(code, create_tac(TAC_LABEL, end_label, NULL, NULL));
            break;
        }
        
        case NODE_BLOCK: {
            for (int i = 0; i < node->child_count; i++) {
                code = append_tac(code, gen_stmt(node->children[i]));
            }
            break;
        }
        
        case NODE_EXPR_STMT: {
            if (node->child_count > 0) {
                char *result_var = NULL;
                code = gen_expr(node->children[0], &result_var);
            }
            break;
        }
        
        default:
            for (int i = 0; i < node->child_count; i++) {
                code = append_tac(code, gen_stmt(node->children[i]));
            }
            break;
    }
    
    return code;
}

TAC* generate_tac(ASTNode *root) {
    if (!root) return NULL;
    
    if (root->type == NODE_PROGRAM) {
        TAC *code = NULL;
        for (int i = 0; i < root->child_count; i++) {
            code = append_tac(code, gen_stmt(root->children[i]));
        }
        return code;
    }
    
    return gen_stmt(root);
}