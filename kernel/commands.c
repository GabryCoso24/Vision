/**
 * @file commands.c
 * @brief Vision OS Command Interpreter
 * 
 * Implements the command-line interface (CLI) for Vision OS kernel.
 * Provides: system commands, file operations, C interpreter, script execution
 */

#include "include/commands.h"
#include "include/terminal.h"
#include "include/keyboard.h"
#include "include/string.h"
#include "include/filesystem.h"
#include "include/editor.h"

const char* VISION_VERSION = "0.1.0";
extern bool terronia_mode;

// ============ Character Type Helpers ============
static bool is_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static int c_strncmp(const char* s1, const char* s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (s1[i] != s2[i]) {
            return (unsigned char)s1[i] - (unsigned char)s2[i];
        }
    }
    return 0;
}

/**
 * @brief Check if string starts with prefix
 */
static bool starts_with(const char* str, const char* prefix) {
    if (!str || !prefix) return false;
    return c_strncmp(str, prefix, strlen(prefix)) == 0;
}

/**
 * @brief Trim whitespace in place and return trimmed pointer
 */
static char* trim_in_place(char* str) {
    if (!str) return str;
    
    // Skip leading whitespace
    while (*str && (*str == ' ' || *str == '\t')) {
        str++;
    }

    if (*str == '\0') {
        return str;
    }
    
    // Remove trailing whitespace
    char* end = str + strlen(str) - 1;
    while (end >= str && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) {
        *end = '\0';
        end--;
    }
    
    return str;
}

static void print_u32(uint32_t n) {
    char buf[16];
    int idx = 0;
    if (n == 0) {
        terminal_putchar('0');
        return;
    }
    while (n > 0 && idx < 15) {
        buf[idx++] = (char)('0' + (n % 10));
        n /= 10;
    }
    while (idx > 0) {
        terminal_putchar(buf[--idx]);
    }
}

static void print_perm_string(uint8_t perms, bool is_directory) {
    terminal_putchar(is_directory ? 'd' : '-');
    terminal_putchar((perms & FS_PERM_READ) ? 'r' : '-');
    terminal_putchar((perms & FS_PERM_WRITE) ? 'w' : '-');
    terminal_putchar((perms & FS_PERM_EXEC) ? 'x' : '-');
    print(" ");
}

static bool split_two_args(const char* args, char* a, size_t asz, char* b, size_t bsz) {
    if (!args || !*args) return false;
    while (*args == ' ' || *args == '\t') args++;
    if (!*args) return false;

    size_t i = 0;
    while (*args && *args != ' ' && *args != '\t' && i + 1 < asz) {
        a[i++] = *args++;
    }
    a[i] = '\0';

    while (*args == ' ' || *args == '\t') args++;
    if (!*args) return false;

    i = 0;
    while (*args && *args != ' ' && *args != '\t' && i + 1 < bsz) {
        b[i++] = *args++;
    }
    b[i] = '\0';
    return a[0] != '\0' && b[0] != '\0';
}
// ============ C Interpreter Types & Functions ============

typedef struct {
    char name[32];
    int32_t value;
} c_variable_t;

// Helper to print integers for debug
static void print_int(int32_t val) {
    char buf[16];
    int i = 0;
    if (val < 0) {
        print("-");
        val = -val;
    }
    if (val == 0) {
        print("0");
        return;
    }
    // Convert to string
    while (val > 0) {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    }
    // Print in reverse
    for (int j = i - 1; j >= 0; j--) {
        terminal_putchar(buf[j]);
    }
}

typedef struct {
    c_variable_t vars[64];
    int var_count;
} c_interp_t;

static c_variable_t* c_get_var(c_interp_t* interp, const char* name) {
    if (!name || *name == '\0') return NULL;
    
    for (int i = 0; i < interp->var_count; i++) {
        if (strcmp(interp->vars[i].name, name) == 0) {
            return &interp->vars[i];
        }
    }
    
    if (interp->var_count < 64) {
        c_variable_t* var = &interp->vars[interp->var_count++];
        strncpy(var->name, name, sizeof(var->name) - 1);
        var->name[sizeof(var->name) - 1] = '\0';
        var->value = 0;
        return var;
    }
    return NULL;
}

static size_t c_extract_ident(const char* text, char* out, size_t out_size) {
    size_t len = 0;
    while (len < out_size - 1 && (is_alpha(text[len]) || is_digit(text[len]) || text[len] == '_')) {
        out[len] = text[len];
        len++;
    }
    out[len] = '\0';
    return len;
}

static size_t extract_quoted_string(const char* line, char* out, size_t out_size) {
    const char* start = strchr(line, '"');
    const char* end = start ? strchr(start + 1, '"') : NULL;
    
    if (!start || !end || end <= start + 1) {
        return 0;
    }
    
    size_t len = (size_t)(end - (start + 1));
    if (len >= out_size) len = out_size - 1;
    
    strncpy(out, start + 1, len);
    out[len] = '\0';
    return len;
}

static bool c_eval_expr(c_interp_t* interp, const char* expr, int32_t* result) {
    if (!expr || *expr == '\0') return false;
    
    char clean[256];
    size_t clen = 0;
    
    for (const char* p = expr; *p && clen < sizeof(clean) - 1; p++) {
        if (*p != ' ' && *p != '\t') {
            clean[clen++] = *p;
        }
    }
    clean[clen] = '\0';
    
    if (clean[0] == '!') {
        int32_t val = 0;
        if (c_eval_expr(interp, clean + 1, &val)) {
            *result = !val ? 1 : 0;
            return true;
        }
        return false;
    }
    
    const char* ops[] = {"||", "&&", "==", "!=", "<=", ">=", "<", ">", "+", "-", "*", "/", "%"};
    const int op_count = 13;
    
    for (int op_idx = 0; op_idx < op_count; op_idx++) {
        const char* op = ops[op_idx];
        
        for (int i = (int)strlen(clean) - 1; i >= 0; i--) {
            if (c_strncmp(&clean[i], op, strlen(op)) == 0) {
                char left_part[128], right_part[128];
                
                strncpy(left_part, clean, i);
                left_part[i] = '\0';
                strncpy(right_part, &clean[i + strlen(op)], sizeof(right_part) - 1);
                right_part[sizeof(right_part) - 1] = '\0';
                
                if (*left_part && *right_part) {
                    int32_t left_val = 0, right_val = 0;
                    
                    if (!c_eval_expr(interp, left_part, &left_val)) return false;
                    if (!c_eval_expr(interp, right_part, &right_val)) return false;
                    
                    if (strcmp(op, "+") == 0) *result = left_val + right_val;
                    else if (strcmp(op, "-") == 0) *result = left_val - right_val;
                    else if (strcmp(op, "*") == 0) *result = left_val * right_val;
                    else if (strcmp(op, "/") == 0) *result = (right_val != 0) ? (left_val / right_val) : 0;
                    else if (strcmp(op, "%") == 0) *result = (right_val != 0) ? (left_val % right_val) : 0;
                    else if (strcmp(op, "<") == 0) *result = left_val < right_val ? 1 : 0;
                    else if (strcmp(op, ">") == 0) *result = left_val > right_val ? 1 : 0;
                    else if (strcmp(op, "<=") == 0) *result = left_val <= right_val ? 1 : 0;
                    else if (strcmp(op, ">=") == 0) *result = left_val >= right_val ? 1 : 0;
                    else if (strcmp(op, "==") == 0) *result = left_val == right_val ? 1 : 0;
                    else if (strcmp(op, "!=") == 0) *result = left_val != right_val ? 1 : 0;
                    else if (strcmp(op, "&&") == 0) *result = (left_val && right_val) ? 1 : 0;
                    else if (strcmp(op, "||") == 0) *result = (left_val || right_val) ? 1 : 0;
                    
                    return true;
                }
                break;
            }
        }
    }
    
    if (is_digit(clean[0]) || (clean[0] == '-' && is_digit(clean[1]))) {
        *result = 0;
        int i = 0;
        if (clean[i] == '-') i++;
        while (is_digit(clean[i])) {
            *result = *result * 10 + (clean[i] - '0');
            i++;
        }
        if (clean[0] == '-') *result = -*result;
        return true;
    }
    
    c_variable_t* var = c_get_var(interp, clean);
    if (var) {
        *result = var->value;
        return true;
    }
    
    return false;
}

static size_t sscanf_simple(const char* str, const char* fmt, int* a, int* b) {
    int count = 0;
    const char* p = str;
    const char* f = fmt;

    while (*f && *p) {
        if (*f == '%' && *(f + 1) == 'd') {
            int val = 0;
            while (*p >= '0' && *p <= '9') {
                val = val * 10 + (*p - '0');
                p++;
            }
            if (count == 0) {
                *a = val;
            } else if (count == 1) {
                *b = val;
            }
            count++;
            f += 2;
        } else if (*f == *p) {
            f++;
            p++;
        } else {
            f++;
            p++;
        }
    }

    return count;
}

static void wait_help_continue(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK));
    print("\n-- Press ENTER to continue --");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));

    while (1) {
        uint8_t sc = keyboard_read_scancode();
        if (sc == 0xE0) {
            keyboard_read_scancode();
            continue;
        }
        if (!(sc & 0x80) && (sc & 0x7F) == 0x1C) {
            break;
        }
    }
    print("\n");
}

// Execute printf statement with variable support
static void exec_printf(c_interp_t* interp, const char* stmt) {
    // Extract format string and arguments
    const char* fmt_start = strchr(stmt, '"');
    if (!fmt_start) return;
    
    const char* fmt_end = strchr(fmt_start + 1, '"');
    if (!fmt_end) return;
    
    char fmt_buf[256];
    size_t fmt_len = (size_t)(fmt_end - (fmt_start + 1));
    if (fmt_len >= sizeof(fmt_buf)) fmt_len = sizeof(fmt_buf) - 1;
    strncpy(fmt_buf, fmt_start + 1, fmt_len);
    fmt_buf[fmt_len] = '\0';
    
    // Look for arguments after format string
    const char* args = fmt_end + 1;
    while (*args && (*args == ' ' || *args == ',' || *args == '\t')) args++;
    
    // Process format string
    char out[512];
    size_t out_len = 0;
    const char* f = fmt_buf;
    
    while (*f && out_len < sizeof(out) - 1) {
        if (*f == '%') {
            f++;
            if (*f == 'd') {
                // Get next argument (variable or number)
                char arg_name[64];
                size_t arg_len = 0;
                while (*args && *args != ',' && *args != ')' && arg_len < sizeof(arg_name) - 1) {
                    if (*args != ' ' && *args != '\t') {
                        arg_name[arg_len++] = *args;
                    }
                    args++;
                }
                arg_name[arg_len] = '\0';
                
                int32_t val = 0;
                if (c_eval_expr(interp, arg_name, &val)) {
                    // Convert number to string
                    char num_buf[32];
                    int num_len = 0;
                    bool negative = false;
                    
                    if (val < 0) {
                        negative = true;
                        val = -val;
                    }
                    
                    if (val == 0) {
                        num_buf[num_len++] = '0';
                    } else {
                        while (val > 0 && num_len < 30) {
                            num_buf[num_len++] = (char)('0' + (val % 10));
                            val /= 10;
                        }
                    }
                    
                    if (negative && out_len < sizeof(out) - 1) {
                        out[out_len++] = '-';
                    }
                    
                    for (int i = num_len - 1; i >= 0 && out_len < sizeof(out) - 1; i--) {
                        out[out_len++] = num_buf[i];
                    }
                }
                
                // Skip to next arg
                while (*args && (*args == ' ' || *args == ',' || *args == '\t')) args++;
                f++;
            } else if (*f == 'c') {
                // Character
                char arg_name[64];
                size_t arg_len = 0;
                while (*args && *args != ',' && *args != ')' && arg_len < sizeof(arg_name) - 1) {
                    if (*args != ' ' && *args != '\t') {
                        arg_name[arg_len++] = *args;
                    }
                    args++;
                }
                arg_name[arg_len] = '\0';
                
                int32_t val = 0;
                if (c_eval_expr(interp, arg_name, &val)) {
                    out[out_len++] = (char)(val & 0xFF);
                }
                
                while (*args && (*args == ' ' || *args == ',' || *args == '\t')) args++;
                f++;
            } else {
                out[out_len++] = '%';
            }
        } else if (*f == '\\' && *(f + 1) == 'n') {
            out[out_len++] = '\n';
            f += 2;
        } else {
            out[out_len++] = *f++;
        }
    }
    out[out_len] = '\0';
    print(out);
}

// Execute puts statement
static void exec_puts(c_interp_t* interp, const char* stmt) {
    char text[256];
    if (extract_quoted_string(stmt, text, sizeof(text)) > 0) {
        print(text);
        print("\n");
    }
}

// Execute scanf statement
static void exec_scanf(c_interp_t* interp, const char* stmt) {
    // Extract format and variable name
    const char* fmt_start = strchr(stmt, '"');
    if (!fmt_start) return;
    
    const char* fmt_end = strchr(fmt_start + 1, '"');
    if (!fmt_end) return;
    
    char fmt_buf[64];
    size_t fmt_len = (size_t)(fmt_end - (fmt_start + 1));
    if (fmt_len >= sizeof(fmt_buf)) fmt_len = sizeof(fmt_buf) - 1;
    strncpy(fmt_buf, fmt_start + 1, fmt_len);
    fmt_buf[fmt_len] = '\0';
    
    // Get variable name (after &)
    const char* args = fmt_end + 1;
    while (*args && *args != '&') args++;
    if (*args == '&') args++;
    while (*args && (*args == ' ' || *args == '\t')) args++;
    
    char var_name[64];
    size_t var_len = 0;
    while (*args && *args != ')' && *args != ',' && var_len < sizeof(var_name) - 1) {
        if (*args != ' ' && *args != '\t') {
            var_name[var_len++] = *args;
        }
        args++;
    }
    var_name[var_len] = '\0';
    
    // Read input from user
    char input[128];
    size_t input_len = 0;
    
    while (input_len < sizeof(input) - 1) {
        char c = read_key();
        if (c == '\n') {
            print("\n");
            break;
        } else if (c == '\b' || c == 127) {
            if (input_len > 0) {
                input_len--;
                terminal_putchar('\b');
                terminal_putchar(' ');
                terminal_putchar('\b');
            }
        } else if (c >= 32 && c < 127) {
            input[input_len++] = c;
            terminal_putchar(c);
        }
    }
    input[input_len] = '\0';
    
    // Parse input based on format
    if (strcmp(fmt_buf, "%d") == 0) {
        // Parse as integer
        int32_t val = 0;
        bool negative = false;
        size_t i = 0;
        
        if (input[0] == '-') {
            negative = true;
            i = 1;
        }
        
        while (i < input_len && input[i] >= '0' && input[i] <= '9') {
            val = val * 10 + (input[i] - '0');
            i++;
        }
        
        if (negative) val = -val;
        
        c_variable_t* var = c_get_var(interp, var_name);
        if (var) {
            var->value = val;
        }
    }
}

// Execute getchar()
static int exec_getchar(void) {
    char c = read_key();
    terminal_putchar(c);
    return (int)c;
}

static void run_c_script(const uint8_t* data, size_t size) {
    #define MAX_LINES 200
    #define MAX_LINE_LEN 128
    #define MAX_ITERATIONS 1000
    
    c_interp_t interp = {0};
    
    char lines[MAX_LINES][MAX_LINE_LEN];
    int line_count = 0;
    size_t pos = 0;
    
    for (size_t i = 0; i <= size && line_count < MAX_LINES; i++) {
        char c = (i < size) ? (char)data[i] : '\n';
        
        if (c == '\r') continue;
        
        if (c == '\n' || i == size) {
            if (pos < MAX_LINE_LEN) {
                lines[line_count][pos] = '\0';
                line_count++;
            }
            pos = 0;
            continue;
        }
        
        if (pos < MAX_LINE_LEN - 1) {
            lines[line_count][pos++] = c;
        }
    }
    
    for (int line_idx = 0; line_idx < line_count; line_idx++) {
        char* line = lines[line_idx];
        char* clean = trim_in_place(line);
        
        if (!*clean) continue;
        if (clean[0] == '#' || starts_with(clean, "//")) continue;
        if (starts_with(clean, "#include") || starts_with(clean, "int main")) continue;
        if (strcmp(clean, "{") == 0 || strcmp(clean, "}") == 0) continue;
        if (strcmp(clean, "return 0;") == 0) break;
        
        // Variable declaration
        if (starts_with(clean, "int ") || starts_with(clean, "char ")) {
            const char* p = starts_with(clean, "int ") ? clean + 4 : clean + 5;
            char var_name[32];
            size_t name_len = c_extract_ident(p, var_name, sizeof(var_name));
            
            c_variable_t* var = c_get_var(&interp, var_name);
            if (var) {
                p += name_len;
                while (*p && (*p == ' ' || *p == '\t')) p++;
                
                if (*p == '=') {
                    p++;
                    while (*p && (*p == ' ' || *p == '\t')) p++;
                    
                    char expr[128];
                    size_t expr_len = 0;
                    while (*p && *p != ';' && expr_len < sizeof(expr) - 1) {
                        expr[expr_len++] = *p++;
                    }
                    expr[expr_len] = '\0';
                    
                    int32_t val = 0;
                    if (c_eval_expr(&interp, expr, &val)) {
                        var->value = val;
                    }
                }
            }
        }
        // Assignment
        else if (strchr(clean, '=')) {
            char var_name[32];
            size_t name_len = c_extract_ident(clean, var_name, sizeof(var_name));
            
            const char* p = clean + name_len;
            while (*p && (*p == ' ' || *p == '\t')) p++;
            
            if (*p == '=' && *(p+1) != '=') {
                p++;
                
                while (*p && (*p == ' ' || *p == '\t')) p++;
                
                char expr[128];
                size_t expr_len = 0;
                while (*p && *p != ';' && expr_len < sizeof(expr) - 1) {
                    expr[expr_len++] = *p++;
                }
                expr[expr_len] = '\0';
                
                c_variable_t* var = c_get_var(&interp, var_name);
                if (var) {
                    int32_t val = 0;
                    if (c_eval_expr(&interp, expr, &val)) {
                        var->value = val;
                    }
                }
            } else if (*p != '=' && *(p+1) == '=') {
                // Compound assignment (+=, -=, etc.)
                char op = *p;
                p += 2;
                
                while (*p && (*p == ' ' || *p == '\t')) p++;
                
                char expr[128];
                size_t expr_len = 0;
                while (*p && *p != ';' && expr_len < sizeof(expr) - 1) {
                    expr[expr_len++] = *p++;
                }
                expr[expr_len] = '\0';
                
                c_variable_t* var = c_get_var(&interp, var_name);
                if (var) {
                    int32_t val = 0;
                    if (c_eval_expr(&interp, expr, &val)) {
                        if (op == '+') var->value += val;
                        else if (op == '-') var->value -= val;
                        else if (op == '*') var->value *= val;
                        else if (op == '/') var->value = (val != 0) ? (var->value / val) : 0;
                    }
                }
            }
        }
        // scanf
        else if (starts_with(clean, "scanf(")) {
            exec_scanf(&interp, clean);
        }
        // printf
        else if (starts_with(clean, "printf(")) {
            exec_printf(&interp, clean);
        }
        // puts
        else if (starts_with(clean, "puts(")) {
            exec_puts(&interp, clean);
        }
        // echo
        else if (starts_with(clean, "echo(")) {
            exec_puts(&interp, clean);
        }
        // if statement
        else if (starts_with(clean, "if(") || starts_with(clean, "if (")) {
            // Extract condition
            const char* cond_start = strchr(clean, '(');
            const char* cond_end = cond_start ? strchr(cond_start, ')') : NULL;
            
            if (cond_start && cond_end) {
                char cond[128];
                size_t cond_len = (size_t)(cond_end - (cond_start + 1));
                if (cond_len >= sizeof(cond)) cond_len = sizeof(cond) - 1;
                strncpy(cond, cond_start + 1, cond_len);
                cond[cond_len] = '\0';
                
                int32_t result = 0;
                bool condition_met = false;
                if (c_eval_expr(&interp, cond, &result)) {
                    condition_met = (result != 0);
                }
                
                // Find if/else body
                int body_start = -1, body_end = -1, else_start = -1;
                int brace_depth = 0;
                int search_start = line_idx;
                
                // Check if opening brace is on the same line as if
                const char* after_paren = cond_end + 1;
                while (*after_paren && (*after_paren == ' ' || *after_paren == '\t')) after_paren++;
                if (*after_paren == '{') {
                    body_start = line_idx + 1;
                    brace_depth = 1;
                    search_start = line_idx + 1;
                }
                
                for (int j = search_start; j < line_count; j++) {
                    char temp_line[MAX_LINE_LEN];
                    strncpy(temp_line, lines[j], sizeof(temp_line) - 1);
                    temp_line[sizeof(temp_line) - 1] = '\0';
                    char* if_line = trim_in_place(temp_line);
                    if (!*if_line) continue;
                    
                    if (strcmp(if_line, "{") == 0 && body_start == -1) {
                        body_start = j + 1;
                        brace_depth++;
                    } else if (strcmp(if_line, "}") == 0) {
                        brace_depth--;
                        if (brace_depth == 0) {
                            body_end = j;
                            
                            // Check for else
                            if (j + 1 < line_count) {
                                char next_copy[MAX_LINE_LEN];
                                strncpy(next_copy, lines[j + 1], sizeof(next_copy) - 1);
                                next_copy[sizeof(next_copy) - 1] = '\0';
                                char* next = trim_in_place(next_copy);
                                if (strcmp(next, "else") == 0 || strcmp(next, "else {") == 0 || starts_with(next, "else {")) {
                                    // Check if else has { on same line
                                    if (strchr(next, '{')) {
                                        else_start = j + 2;
                                    } else {
                                        else_start = j + 3;
                                    }
                                    
                                    // Find else body end
                                    int else_depth = 1;
                                    for (int k = else_start; k < line_count; k++) {
                                        char else_copy[MAX_LINE_LEN];
                                        strncpy(else_copy, lines[k], sizeof(else_copy) - 1);
                                        else_copy[sizeof(else_copy) - 1] = '\0';
                                        char* else_line = trim_in_place(else_copy);
                                        if (strcmp(else_line, "{") == 0) else_depth++;
                                        else if (strcmp(else_line, "}") == 0) {
                                            else_depth--;
                                            if (else_depth == 0) {
                                                body_end = k;
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                            break;
                        }
                    }
                }
                
                if (body_start != -1 && body_end != -1) {
                    int exec_start = body_start;
                    int exec_end = else_start > 0 ? else_start - 2 : body_end;
                    
                    if (!condition_met && else_start > 0) {
                        exec_start = else_start;
                        exec_end = body_end;
                    }
                    
                    if (condition_met || else_start > 0) {
                        for (int body_line = exec_start; body_line < exec_end; body_line++) {
                            char stmt_copy[MAX_LINE_LEN];
                            strncpy(stmt_copy, lines[body_line], sizeof(stmt_copy) - 1);
                            stmt_copy[sizeof(stmt_copy) - 1] = '\0';
                            char* stmt = trim_in_place(stmt_copy);
                            if (!*stmt || stmt[0] == '#' || strcmp(stmt, "{") == 0 || strcmp(stmt, "}") == 0) continue;
                            
                            if (starts_with(stmt, "printf(")) exec_printf(&interp, stmt);
                            else if (starts_with(stmt, "puts(")) exec_puts(&interp, stmt);
                            else if (starts_with(stmt, "echo(")) exec_puts(&interp, stmt);
                        }
                    }
                    
                    line_idx = body_end;
                }
            }
        }
        // while loop
        else if (starts_with(clean, "while(") || starts_with(clean, "while (")) {
            print("[DEBUG] Found while loop!\n");
            // Extract condition
            const char* cond_start = strchr(clean, '(');
            const char* cond_end = cond_start ? strchr(cond_start, ')') : NULL;
            
            if (cond_start && cond_end) {
                char cond[128];
                size_t cond_len = (size_t)(cond_end - (cond_start + 1));
                if (cond_len >= sizeof(cond)) cond_len = sizeof(cond) - 1;
                strncpy(cond, cond_start + 1, cond_len);
                cond[cond_len] = '\0';
                
                print("[DEBUG] Condition: ");
                print(cond);
                print("\n");
                
                // Find body - check if { is on the same line first
                int body_start = -1, body_end = -1;
                int brace_depth = 0;
                int search_start = line_idx;
                
                // Check if opening brace is on the same line as while
                const char* after_paren = cond_end + 1;
                while (*after_paren && (*after_paren == ' ' || *after_paren == '\t')) after_paren++;
                if (*after_paren == '{') {
                    // Brace on same line, body starts next line
                    body_start = line_idx + 1;
                    brace_depth = 1;
                    search_start = line_idx + 1;
                    print("[DEBUG] Opening brace on same line\n");
                }
                
                for (int j = search_start; j < line_count; j++) {
                    char temp_line[MAX_LINE_LEN];
                    strncpy(temp_line, lines[j], sizeof(temp_line) - 1);
                    temp_line[sizeof(temp_line) - 1] = '\0';
                    char* while_line = trim_in_place(temp_line);
                    if (!*while_line) continue;
                    
                    if (strcmp(while_line, "{") == 0 && body_start == -1) {
                        body_start = j + 1;
                        brace_depth++;
                    } else if (strcmp(while_line, "}") == 0) {
                        brace_depth--;
                        if (brace_depth == 0) {
                            body_end = j;
                            break;
                        }
                    }
                }
                
                print("[DEBUG] body_start=");
                print_int(body_start);
                print(" body_end=");
                print_int(body_end);
                print("\n");
                
                if (body_start != -1 && body_end != -1) {
                    print("[DEBUG] Entering while execution\n");
                    // DEBUG: Print condition and variable value
                    c_variable_t* debug_var = c_get_var(&interp, "x");
                    print("[DEBUG] while condition: ");
                    print(cond);
                    print(" | x=");
                    if (debug_var) {
                        print_int(debug_var->value);
                    } else {
                        print("null");
                    }
                    print("\n");
                    
                    int iterations = 0;
                    while (iterations < MAX_ITERATIONS) {
                        int32_t result = 0;
                        bool eval_ok = c_eval_expr(&interp, cond, &result);
                        
                        // DEBUG: Print evaluation result
                        print("[DEBUG] eval_ok=");
                        print_int(eval_ok ? 1 : 0);
                        print(" result=");
                        print_int(result);
                        print("\n");
                        
                        if (!eval_ok || result == 0) {
                            break;
                        }
                        
                        for (int body_line = body_start; body_line < body_end; body_line++) {
                            // Make a copy of the line to avoid modifying original
                            char stmt_copy[MAX_LINE_LEN];
                            strncpy(stmt_copy, lines[body_line], sizeof(stmt_copy) - 1);
                            stmt_copy[sizeof(stmt_copy) - 1] = '\0';
                            char* stmt = trim_in_place(stmt_copy);
                            if (!*stmt || stmt[0] == '#') continue;
                            
                            if (starts_with(stmt, "printf(")) {
                                exec_printf(&interp, stmt);
                            } else if (starts_with(stmt, "puts(")) {
                                exec_puts(&interp, stmt);
                            } else if (starts_with(stmt, "echo(")) {
                                exec_puts(&interp, stmt);
                            } else if (starts_with(stmt, "scanf(")) {
                                exec_scanf(&interp, stmt);
                            } else if (strchr(stmt, '=')) {
                                // Check if it's assignment (=) not comparison (==)
                                print("[DEBUG] Found assignment: ");
                                print(stmt);
                                print("\n");
                                char var_name[32];
                                size_t name_len = c_extract_ident(stmt, var_name, sizeof(var_name));
                                const char* p = stmt + name_len;
                                while (*p && (*p == ' ' || *p == '\t')) p++;
                                if (*p == '=' && *(p+1) != '=') {
                                    p++;
                                    while (*p && (*p == ' ' || *p == '\t')) p++;
                                    char expr[128];
                                    size_t expr_len = 0;
                                    while (*p && *p != ';' && expr_len < sizeof(expr) - 1) {
                                        expr[expr_len++] = *p++;
                                    }
                                    expr[expr_len] = '\0';
                                    print("[DEBUG] Assignment var=");
                                    print(var_name);
                                    print(" expr=");
                                    print(expr);
                                    print("\n");
                                    c_variable_t* var = c_get_var(&interp, var_name);
                                    if (var) {
                                        int32_t val = 0;
                                        if (c_eval_expr(&interp, expr, &val)) {
                                            var->value = val;
                                            print("[DEBUG] Assigned ");
                                            print(var_name);
                                            print("=");
                                            print_int(val);
                                            print("\n");
                                        } else {
                                            print("[DEBUG] Failed to eval expr\n");
                                        }
                                    } else {
                                        print("[DEBUG] Variable not found\n");
                                    }
                                }
                            }
                        }
                        iterations++;
                    }
                    line_idx = body_end;
                }
            }
        }
        // for loop
        else if (starts_with(clean, "for(")) {
            int init = 0, limit = 0;
            if ((sscanf_simple(clean, "for(int i=%d; i<%d; i++)", &init, &limit) == 2) ||
                (sscanf_simple(clean, "for(int i = %d; i < %d; i++)", &init, &limit) == 2)) {
                
                if (limit - init > MAX_ITERATIONS) limit = init + MAX_ITERATIONS;
                
                int body_start = -1, body_end = -1;
                int brace_depth = 0;
                int search_start = line_idx;
                
                // Check if opening brace is on the same line as for
                const char* brace_pos = strchr(clean, '{');
                if (brace_pos) {
                    body_start = line_idx + 1;
                    brace_depth = 1;
                    search_start = line_idx + 1;
                }
                
                for (int j = search_start; j < line_count; j++) {
                    char temp_line[MAX_LINE_LEN];
                    strncpy(temp_line, lines[j], sizeof(temp_line) - 1);
                    temp_line[sizeof(temp_line) - 1] = '\0';
                    char* loop_line = trim_in_place(temp_line);
                    if (!*loop_line) continue;
                    
                    if (strcmp(loop_line, "{") == 0 && body_start == -1) {
                        body_start = j + 1;
                        brace_depth++;
                    } else if (strcmp(loop_line, "}") == 0) {
                        brace_depth--;
                        if (brace_depth == 0) {
                            body_end = j;
                            break;
                        }
                    }
                }
                
                if (body_start != -1 && body_end != -1) {
                    c_variable_t* loop_var = c_get_var(&interp, "i");
                    
                    for (int i = init; i < limit; i++) {
                        if (loop_var) loop_var->value = i;
                        
                        for (int body_line = body_start; body_line < body_end; body_line++) {
                            char stmt_copy[MAX_LINE_LEN];
                            strncpy(stmt_copy, lines[body_line], sizeof(stmt_copy) - 1);
                            stmt_copy[sizeof(stmt_copy) - 1] = '\0';
                            char* stmt = trim_in_place(stmt_copy);
                            if (!*stmt || stmt[0] == '#') continue;
                            
                            if (starts_with(stmt, "printf(")) {
                                exec_printf(&interp, stmt);
                            } else if (starts_with(stmt, "puts(")) {
                                exec_puts(&interp, stmt);
                            } else if (starts_with(stmt, "echo(")) {
                                exec_puts(&interp, stmt);
                            }
                        }
                    }
                    line_idx = body_end;
                }
            }
        }
    }
}

// ============ Help Display ============

void show_help(void) {
    terminal_initialize();
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("=== Vision OS v0.1.0 - Command Reference ===\n\n");
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_BROWN, VGA_COLOR_BLACK));
    print("SYSTEM:\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print(" help version uname whoami date stats\n");
    print(" echo clear layout man terronia examples\n\n");
    
    wait_help_continue();
    terminal_initialize();
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_BROWN, VGA_COLOR_BLACK));
    print("FILESYSTEM:\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print(" ls [DIR]   cd DIR      pwd\n");
    print(" mkdir DIR  touch FILE  rm FILE\n");
    print(" edit FILE  cat FILE    cp SRC DST\n");
    print(" mv SRC DST mkx FILE    chmodx FILE\n\n");
    
    wait_help_continue();
    terminal_initialize();
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_BROWN, VGA_COLOR_BLACK));
    print("TEXT & SCRIPTS:\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print(" wc FILE   head FILE   tail FILE\n");
    print(" run FILE  (executes .vex or .c scripts)\n");
    print(" examples  (create demo files)\n\n");
    
    wait_help_continue();
    terminal_initialize();
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("EDITOR: Ctrl+S=Save Ctrl+Q=Quit\n");
    print("        Arrow Keys / Tab=4spaces\n\n");
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_BROWN, VGA_COLOR_BLACK));
    print("KEYBOARD LAYOUTS:\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print(" layout us|it|fr|de|es  or  Ctrl+Alt+L\n\n");
    
    print("Try: examples\n");
    print("Then: run hello.vex\n");
    print("      run calc.c\n");
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

void print_available_layouts(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("Available keyboard layouts:\n");
    
    for (int i = 0; i < KB_LAYOUT_COUNT; i++) {
        print(" - ");
        print(keyboard_get_layout_name(i));
        print("\n");
    }
    
    print("\nUse 'layout NAME' to change keyboard layout.\n");
    print("Or press Ctrl+Alt+L to cycle through layouts.\n");
    
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

// ============ Other Commands ============

void clear_screen(void) {
    terminal_initialize();
}

void show_version(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_MAGENTA, VGA_COLOR_BLACK));
    print("Vision OS version ");
    print(VISION_VERSION);
    print("\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
}

void show_uname(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
    print("Vision OS\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print("Kernel: Vision OS v");
    print(VISION_VERSION);
    print("\nArchitecture: x86_64\n");
    print("Mode: Bare Metal / 32-bit Protected Mode\n");
}

void show_stats(void) {
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_MAGENTA, VGA_COLOR_BLACK));
    print("Vision OS Statistics:\n");
    terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    print("Kernel Version: ");
    print(VISION_VERSION);
    print("\n");
    print("Terminal: 80x25 characters\n");
    print("Build: Bare Metal x86_64\n");
}

void toggle_terronia(void) {
    terronia_mode = !terronia_mode;
    
    if (terronia_mode) {
        terminal_set_color(vga_entry_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK));
        print("TERRONIA MODE ATTIVATA!\n");
        keyboard_set_layout(KB_LAYOUT_IT);
    } else {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
        print("Terronia mode deactivated\n");
        keyboard_set_layout(KB_LAYOUT_US);
    }
}

void handle_layout_command(const char* args) {
    if (args == NULL || *args == '\0') {
        print("Current keyboard layout: ");
        print(keyboard_get_layout_name(keyboard_get_current_layout()));
        print("\n");
        print_available_layouts();
        return;
    }
    
    keyboard_layout_t selected_layout = KB_LAYOUT_COUNT;
    
    for (int i = 0; i < KB_LAYOUT_COUNT; i++) {
        if (strcmp(args, keyboard_get_layout_name(i)) == 0) {
            selected_layout = i;
            break;
        }
    }
    
    if (selected_layout < KB_LAYOUT_COUNT) {
        keyboard_set_layout(selected_layout);
        print("Keyboard layout set to: ");
        print(keyboard_get_layout_name(selected_layout));
        print("\n");
    } else {
        terminal_set_color(vga_entry_color(VGA_COLOR_RED, VGA_COLOR_BLACK));
        print("Invalid layout: ");
        print(args);
        print("\n");
        print_available_layouts();
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    }
}

static bool has_extension(const char* path, const char* ext) {
    if (!path || !ext) return false;

    size_t path_len = strlen(path);
    size_t ext_len = strlen(ext);
    if (path_len < ext_len) return false;

    return strcmp(path + (path_len - ext_len), ext) == 0;
}

static void create_or_update_example(const char* path, const char* content, bool executable) {
    fs_node_t* node = fs_open(path);
    bool created = false;

    if (!node) {
        node = fs_create_file(path, false);
        created = true;
    }

    if (!node || node->file.is_directory) {
        print("[ERR] Cannot create/update: ");
        print(path);
        print("\n");
        return;
    }

    if (!fs_write_file(path, (const uint8_t*)content, strlen(content))) {
        print("[ERR] Write failed: ");
        print(path);
        print("\n");
        return;
    }

    if (executable) {
        node->file.permissions |= FS_PERM_EXEC;
    }

    print(created ? "[OK] Created: " : "[OK] Updated: ");
    print(path);
    if (executable) {
        print(" (executable)");
    }
    print("\n");
}

static void run_vex_script(const uint8_t* data, size_t size) {
    #define MAX_VEX_LINES 100
    #define MAX_VEX_LINE_LEN 128
    
    char lines[MAX_VEX_LINES][MAX_VEX_LINE_LEN];
    int line_count = 0;
    size_t pos = 0;

    for (size_t i = 0; i <= size && line_count < MAX_VEX_LINES; i++) {
        char c = (i < size) ? (char)data[i] : '\n';
        if (c == '\r') {
            continue;
        }

        if (c == '\n' || i == size) {
            if (pos < MAX_VEX_LINE_LEN) {
                lines[line_count][pos] = '\0';
                line_count++;
            }
            pos = 0;
            continue;
        }

        if (pos < MAX_VEX_LINE_LEN - 1) {
            lines[line_count][pos++] = c;
        }
    }

    for (int idx = 0; idx < line_count; idx++) {
        char* clean = trim_in_place(lines[idx]);
        if (*clean && clean[0] != '#') {
            execute_command(clean);
        }
    }
}

// ============ Main Command Executor ============

void execute_command(const char* command) {
    if (!command || *command == '\0') {
        return;
    }

    char cmd_copy[256];
    strncpy(cmd_copy, command, sizeof(cmd_copy) - 1);
    cmd_copy[sizeof(cmd_copy) - 1] = '\0';

    char* space_pos = (char*)strchr(cmd_copy, ' ');
    char* cmd = cmd_copy;
    const char* args = NULL;

    if (space_pos) {
        *space_pos = '\0';
        args = space_pos + 1;
        while (*args && (*args == ' ' || *args == '\t')) {
            args++;
        }
        if (!*args) args = NULL;
    }

    if (strcmp(cmd, "help") == 0) {
        show_help();
    } else if (strcmp(cmd, "clear") == 0) {
        clear_screen();
    } else if (strcmp(cmd, "version") == 0) {
        show_version();
    } else if (strcmp(cmd, "uname") == 0) {
        show_uname();
    } else if (strcmp(cmd, "whoami") == 0) {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
        print("root@VisionOS\n");
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    } else if (strcmp(cmd, "date") == 0) {
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_MAGENTA, VGA_COLOR_BLACK));
        print("8 marzo 2026");
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
        print("\n");
    } else if (strcmp(cmd, "stats") == 0) {
        show_stats();
    } else if (strcmp(cmd, "echo") == 0) {
        if (args) {
            print(args);
        }
        print("\n");
    } else if (strcmp(cmd, "layout") == 0) {
        handle_layout_command(args);
    } else if (strcmp(cmd, "man") == 0 || strcmp(cmd, "info") == 0) {
        if (!args) {
            print("Usage: man COMMAND\n");
        } else {
            print("No manual for: ");
            print(args);
            print("\n");
        }
    } else if (strcmp(cmd, "terronia") == 0) {
        toggle_terronia();
    } else if (strcmp(cmd, "examples") == 0) {
        print("[INFO] Creating example files...\n\n");
        
        const char* hello_vex = "# hello.vex - Vision script example\necho Hello from Vision OS!\necho Current directory:\npwd\necho Done!";
        create_or_update_example("hello.vex", hello_vex, true);
        
        const char* simple_c = "#include <stdio.h>\nint main() {\n    puts(\"Test 1\");\n    puts(\"Test 2\");\n    puts(\"Test 3\");\n    return 0;\n}";
        create_or_update_example("simple.c", simple_c, false);
        
        const char* loop_c = "#include <stdio.h>\nint main() {\n    for(int i = 0; i < 5; i++) {\n        printf(\"%d \", i);\n    }\n    puts(\"\");\n    return 0;\n}";
        create_or_update_example("loop.c", loop_c, false);
        
        const char* vars_c = "#include <stdio.h>\nint main() {\n    int x = 10;\n    int y = 3;\n    int sum = x + y;\n    int prod = x * y;\n    printf(\"%d\", sum);\n    puts(\" \" );\n    printf(\"%d\", prod);\n    puts(\"\");\n    return 0;\n}";
        create_or_update_example("vars.c", vars_c, false);

        const char* cond_c = "#include <stdio.h>\nint main() {\n    int x = 5;\n    if (x > 3) {\n        puts(\"x greater than 3\");\n    }\n    if (x < 10) {\n        puts(\"x less than 10\");\n    }\n    return 0;\n}";
        create_or_update_example("cond.c", cond_c, false);
        
        const char* input_c = "#include <stdio.h>\nint main() {\n    int num;\n    puts(\"Enter a number:\");\n    scanf(\"%d\", &num);\n    printf(\"You entered: %d\\n\", num);\n    if (num > 0) {\n        puts(\"Positive!\");\n    } else {\n        puts(\"Not positive\");\n    }\n    return 0;\n}";
        create_or_update_example("input.c", input_c, false);
        
        const char* count_c = "#include <stdio.h>\nint main() {\n    int x = 0;\n    while (x < 3) {\n        printf(\"x=%d\\n\", x);\n        x = x + 1;\n        printf(\"after x=%d\\n\", x);\n    }\n    puts(\"Done!\");\n    return 0;\n}";
        create_or_update_example("count.c", count_c, false);
        
        print("\nExamples created! Try:\n");
        print("  run hello.vex\n");
        print("  run simple.c\n");
        print("  run loop.c\n");
        print("  run vars.c\n");
        print("  run cond.c\n");
        print("  run input.c   (interactive input test)\n");
        print("  run count.c   (while loop test)\n");
    } else if (strcmp(cmd, "pwd") == 0) {
        print(fs_get_current_path());
        print("\n");
    } else if (strcmp(cmd, "ls") == 0) {
        fs_node_t* dir = fs_open(args ? args : fs_get_current_path());
        if (!dir) {
            print("Directory not found\n");
            return;
        }
        if (!dir->file.is_directory) {
            print("Not a directory\n");
            return;
        }
        
        for (fs_node_t* child = dir->children; child; child = child->next_sibling) {
            print_perm_string(child->file.permissions, child->file.is_directory);
            if (child->file.is_directory) {
                terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK));
                print(child->file.name);
                print("/");
            } else if (child->file.permissions & FS_PERM_EXEC) {
                terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
                print(child->file.name);
                print("*");
            } else {
                terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
                print(child->file.name);
            }
            print("\n");
        }
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    } else if (strcmp(cmd, "cd") == 0) {
        if (!args) {
            print("Please specify a directory\n");
            return;
        }
        
        fs_node_t* target = fs_open(args);
        if (!target || !target->file.is_directory) {
            print("Directory not found: ");
            print(args);
            print("\n");
        } else {
            fs_change_directory(args);
        }
    } else if (strcmp(cmd, "mkdir") == 0) {
        if (!args) {
            print("Usage: mkdir DIR\n");
            return;
        }
        
        if (fs_create_file(args, true)) {
            print("Directory created: ");
            print(args);
            print("\n");
        } else {
            print("Failed to create directory\n");
        }
    } else if (strcmp(cmd, "touch") == 0 || strcmp(cmd, "create") == 0) {
        if (!args) {
            print("Usage: touch FILE\n");
            return;
        }
        
        if (fs_create_file(args, false)) {
            print("File created: ");
            print(args);
            print("\n");
        }
    } else if (strcmp(cmd, "cat") == 0) {
        if (!args) {
            print("Usage: cat FILE\n");
            return;
        }
        
        fs_node_t* node = fs_open(args);
        if (!node || node->file.is_directory) {
            print("File not found: ");
            print(args);
            print("\n");
            return;
        }
        
        print((const char*)node->file.data);
    } else if (strcmp(cmd, "head") == 0) {
        if (!args) {
            print("Usage: head FILE\n");
            return;
        }
        fs_node_t* node = fs_open(args);
        if (!node || node->file.is_directory) {
            print("File not found: ");
            print(args);
            print("\n");
            return;
        }
        if (!node->file.data || node->file.size == 0) {
            return;
        }
        int lines = 0;
        for (uint32_t i = 0; i < node->file.size; i++) {
            char c = (char)node->file.data[i];
            terminal_putchar(c);
            if (c == '\n') {
                lines++;
                if (lines >= 10) break;
            }
        }
    } else if (strcmp(cmd, "tail") == 0) {
        if (!args) {
            print("Usage: tail FILE\n");
            return;
        }
        fs_node_t* node = fs_open(args);
        if (!node || node->file.is_directory) {
            print("File not found: ");
            print(args);
            print("\n");
            return;
        }
        if (!node->file.data || node->file.size == 0) {
            return;
        }

        int nl = 0;
        int32_t start = 0;
        for (int32_t i = (int32_t)node->file.size - 1; i >= 0; i--) {
            if ((char)node->file.data[i] == '\n') {
                nl++;
                if (nl > 10) {
                    start = i + 1;
                    break;
                }
            }
        }
        for (uint32_t i = (uint32_t)start; i < node->file.size; i++) {
            terminal_putchar((char)node->file.data[i]);
        }
    } else if (strcmp(cmd, "wc") == 0) {
        if (!args) {
            print("Usage: wc FILE\n");
            return;
        }
        
        fs_node_t* node = fs_open(args);
        if (!node || node->file.is_directory) {
            print("File not found\n");
            return;
        }
        
        int lines = 1, words = 0, chars = node->file.size;
        int in_word = 0;
        
        for (size_t i = 0; i < node->file.size; i++) {
            char c = ((const char*)node->file.data)[i];
            if (c == '\n') lines++;
            if (c == ' ' || c == '\n' || c == '\t') {
                if (in_word) words++;
                in_word = 0;
            } else {
                in_word = 1;
            }
        }
        if (in_word) words++;
        
        print("Lines: ");
        print_u32((uint32_t)lines);
        print(" Words: ");
        print_u32((uint32_t)words);
        print(" Chars: ");
        print_u32((uint32_t)chars);
        print("\n");
    } else if (strcmp(cmd, "edit") == 0) {
        if (!args) {
            print("Usage: edit FILE\n");
            return;
        }
        
        editor_open(args);
    } else if (strcmp(cmd, "rm") == 0) {
        if (!args) {
            print("Usage: rm FILE\n");
            return;
        }
        
        if (fs_delete_file(args)) {
            print("Deleted: ");
            print(args);
            print("\n");
        } else {
            print("Failed to delete: ");
            print(args);
            print("\n");
        }
    } else if (strcmp(cmd, "cp") == 0) {
        char src[128], dst[128];
        if (!split_two_args(args, src, sizeof(src), dst, sizeof(dst))) {
            print("Usage: cp SRC DST\n");
            return;
        }

        fs_node_t* src_node = fs_open(src);
        if (!src_node || src_node->file.is_directory) {
            print("Source file not found: ");
            print(src);
            print("\n");
            return;
        }

        fs_node_t* dst_node = fs_open(dst);
        if (!dst_node) {
            dst_node = fs_create_file(dst, false);
        }
        if (!dst_node || dst_node->file.is_directory) {
            print("Invalid destination: ");
            print(dst);
            print("\n");
            return;
        }

        if (!fs_write_file(dst, src_node->file.data, src_node->file.size)) {
            print("Copy failed\n");
            return;
        }

        dst_node->file.permissions = src_node->file.permissions;
        print("Copied ");
        print(src);
        print(" -> ");
        print(dst);
        print("\n");
    } else if (strcmp(cmd, "mv") == 0) {
        char src[128], dst[128];
        if (!split_two_args(args, src, sizeof(src), dst, sizeof(dst))) {
            print("Usage: mv SRC DST\n");
            return;
        }

        fs_node_t* src_node = fs_open(src);
        if (!src_node || src_node->file.is_directory) {
            print("Source file not found: ");
            print(src);
            print("\n");
            return;
        }

        fs_node_t* dst_node = fs_open(dst);
        if (!dst_node) {
            dst_node = fs_create_file(dst, false);
        }
        if (!dst_node || dst_node->file.is_directory) {
            print("Invalid destination: ");
            print(dst);
            print("\n");
            return;
        }

        if (!fs_write_file(dst, src_node->file.data, src_node->file.size)) {
            print("Move failed\n");
            return;
        }
        dst_node->file.permissions = src_node->file.permissions;

        if (!fs_delete_file(src)) {
            print("Move partial: copied but could not remove source\n");
            return;
        }

        print("Moved ");
        print(src);
        print(" -> ");
        print(dst);
        print("\n");
    } else if (strcmp(cmd, "run") == 0) {
        if (!args) {
            print("Usage: run FILE\n");
            return;
        }

        fs_node_t* node = fs_open(args);
        if (!node || node->file.is_directory) {
            print("File not found: ");
            print(args);
            print("\n");
            return;
        }

        bool is_c_script = has_extension(args, ".c");
        if (!is_c_script && (node->file.permissions & FS_PERM_EXEC) == 0) {
            print("Permission denied: file is not executable\n");
            return;
        }

        if (is_c_script) {
            run_c_script(node->file.data, node->file.size);
        } else if (has_extension(args, ".vex")) {
            run_vex_script(node->file.data, node->file.size);
        }
    } else if (strcmp(cmd, "mkx") == 0) {
        if (!args) {
            print("Usage: mkx FILE\n");
            return;
        }
        
        char filename[256];
        strncpy(filename, args, sizeof(filename) - 1);
        if (!has_extension(filename, ".vex")) {
            if (strlen(filename) + 4 < sizeof(filename)) {
                strcat(filename, ".vex");
            }
        }

        fs_node_t* node = fs_create_file(filename, false);
        if (!node) {
            print("Failed to create executable file\n");
            return;
        }

        node->file.permissions |= FS_PERM_EXEC;
        print("Executable file created: ");
        print(filename);
        print("\n");
    } else if (strcmp(cmd, "chmodx") == 0) {
        if (!args) {
            print("Specify a filename\n");
            return;
        }

        fs_node_t* node = fs_open(args);
        if (!node || node->file.is_directory) {
            print("File not found: ");
            print(args);
            print("\n");
            return;
        }

        node->file.permissions |= FS_PERM_EXEC;
        print("Execute permission added\n");
    } else {
        terminal_set_color(vga_entry_color(VGA_COLOR_RED, VGA_COLOR_BLACK));
        print("Unknown command: ");
        print(cmd);
        print("\nType 'help' to see available commands.\n");
        terminal_set_color(vga_entry_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
    }
}
