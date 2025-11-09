#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Tokens y variables globales
typedef enum {
    T_EOF,
    T_ERROR,
    T_LBRACE,    // {
    T_RBRACE,    // }
    T_LBRACKET,  // [
    T_RBRACKET,  // ]
    T_COMMA,     // ,
    T_COLON,     // :
    T_STRING,    // "..."
    T_NUMBER,    // 123, -123, 123.45
    T_TRUE,      // true
    T_FALSE,     // false
    T_NULL       // null
} Token;

static FILE* input;
static char lexeme[4096];
static int line = 1;
static int column = 0;
static Token current_token;
static int errors = 0;
static int indent = 0;

// Funciones del lexer
static int next_char() {
    int c = fgetc(input);
    if (c == '\n') {
        line++;
        column = 0;
    } else {
        column++;
    }
    return c;
}

static void skip_whitespace() {
    int c;
    while ((c = next_char()) != EOF) {
        if (!isspace(c)) {
            ungetc(c, input);
            break;
        }
    }
}

static Token read_string() {
    int i = 0;
    lexeme[i++] = '"';  // Include opening quote
    int c;
    
    next_char();  // Skip opening quote
    
    while ((c = next_char()) != EOF) {
        if (c == '"') {
            lexeme[i++] = '"';  // Include closing quote
            lexeme[i] = '\0';
            return T_STRING;
        }
        
        if (c == '\\') {
            lexeme[i++] = c;
            c = next_char();
            if (c == EOF) break;
            lexeme[i++] = c;
            continue;
        }
        
        if (i < sizeof(lexeme) - 2) {  // Leave room for closing quote and null
            lexeme[i++] = c;
        }
    }
    
    return T_ERROR;
}

static Token read_number() {
    int i = 0;
    int c;
    
    c = next_char();
    lexeme[i++] = c;
    
    while ((c = next_char()) != EOF) {
        if (!isdigit(c) && c != '.' && c != 'e' && c != 'E' && c != '+' && c != '-') {
            ungetc(c, input);
            break;
        }
        if (i < sizeof(lexeme) - 1) {
            lexeme[i++] = c;
        }
    }
    
    lexeme[i] = '\0';
    return T_NUMBER;
}

static Token read_identifier() {
    int i = 0;
    int c;
    
    c = next_char();
    lexeme[i++] = c;
    
    while ((c = next_char()) != EOF && isalpha(c)) {
        if (i < sizeof(lexeme) - 1) {
            lexeme[i++] = c;
        }
    }
    
    ungetc(c, input);
    lexeme[i] = '\0';
    
    if (strcmp(lexeme, "true") == 0) return T_TRUE;
    if (strcmp(lexeme, "false") == 0) return T_FALSE;
    if (strcmp(lexeme, "null") == 0) return T_NULL;
    
    return T_ERROR;
}

static Token get_token() {
    skip_whitespace();
    
    int c = next_char();
    if (c == EOF) return T_EOF;
    
    switch (c) {
        case '{': return T_LBRACE;
        case '}': return T_RBRACE;
        case '[': return T_LBRACKET;
        case ']': return T_RBRACKET;
        case ',': return T_COMMA;
        case ':': return T_COLON;
        case '"':
            ungetc(c, input);
            return read_string();
        default:
            if (isdigit(c) || c == '-') {
                ungetc(c, input);
                return read_number();
            }
            if (isalpha(c)) {
                ungetc(c, input);
                return read_identifier();
            }
            return T_ERROR;
    }
}

// Funciones del parser
static void error(const char* msg) {
    fprintf(stderr, "[Línea %d, Columna %d] Error: %s\n", line, column, msg);
    errors++;
}

static void advance() {
    current_token = get_token();
}

static void match(Token expected) {
    if (current_token == expected) {
        advance();
    } else {
        error("Token inesperado");
    }
}

// Funciones de salida XML
static void print_indent() {
    for (int i = 0; i < indent; i++) printf("    ");
}

static void print_open_tag(const char* name) {
    print_indent();
    printf("<%s>\n", name);
}

static void print_close_tag(const char* name) {
    print_indent();
    printf("</%s>\n", name);
}

static void print_value(const char* name, const char* value) {
    print_indent();
    printf("<%s>%s</%s>\n", name, value, name);
}

// Funciones de parsing
static void parse_value(const char* name);
static void parse_object(const char* name);
static void parse_array(const char* name);

static void parse_array(const char* name) {
    print_open_tag(name);
    indent++;
    
    match(T_LBRACKET);
    if (current_token != T_RBRACKET) {
        while (1) {
            parse_value("item");
            if (current_token != T_COMMA) break;
            match(T_COMMA);
        }
    }
    match(T_RBRACKET);
    
    indent--;
    print_close_tag(name);
}

static void parse_object(const char* name) {
    if (name) print_open_tag(name);
    indent++;
    
    match(T_LBRACE);
    if (current_token != T_RBRACE) {
        while (1) {
            if (current_token != T_STRING) {
                error("Se esperaba nombre de atributo");
                break;
            }
            
            // Extraer nombre sin comillas
            char attr_name[4096];
            strncpy(attr_name, lexeme + 1, strlen(lexeme) - 2);
            attr_name[strlen(lexeme) - 2] = '\0';
            
            match(T_STRING);
            match(T_COLON);
            parse_value(attr_name);
            
            if (current_token != T_COMMA) break;
            match(T_COMMA);
        }
    }
    match(T_RBRACE);
    
    indent--;
    if (name) print_close_tag(name);
}

static void parse_value(const char* name) {
    switch (current_token) {
        case T_LBRACE:
            parse_object(name);
            break;
        case T_LBRACKET:
            parse_array(name);
            break;
        case T_STRING:
            print_value(name, lexeme);
            match(T_STRING);
            break;
        case T_NUMBER:
            print_value(name, lexeme);
            match(T_NUMBER);
            break;
        case T_TRUE:
            print_value(name, "true");
            match(T_TRUE);
            break;
        case T_FALSE:
            print_value(name, "false");
            match(T_FALSE);
            break;
        case T_NULL:
            print_value(name, "null");
            match(T_NULL);
            break;
        default:
            error("Valor JSON inválido");
            break;
    }
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s archivo.json\n", argv[0]);
        return 1;
    }
    
    input = fopen(argv[1], "r");
    if (!input) {
        perror("No se pudo abrir el archivo");
        return 1;
    }
    
    advance();
    parse_object(NULL);
    
    fclose(input);
    
    if (errors > 0) {
        fprintf(stderr, "\nSe encontraron %d error(es)\n", errors);
        return 1;
    }
    
    return 0;
}