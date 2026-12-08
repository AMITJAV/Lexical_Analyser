#ifndef LEXER_H
#define LEXER_H

#define MAX_KEYWORDS 20
#define MAX_TOKEN_SIZE 100
#define MAX_TOKENS 500
#define MAX_ERRORS 100


typedef enum
{
    KEYWORD,
    OPERATOR,
    SPECIAL_CHARACTER,
    CONSTANT,
    IDENTIFIER,
    PREPROCESSOR,
    UNKNOWN,
    END_OF_FILE
} TokenType;


typedef struct
{
    char lexeme[MAX_TOKEN_SIZE];
    TokenType type;
    int line;
} Token;


typedef struct
{
    int line;
    char lexeme[MAX_TOKEN_SIZE];
    char message[100];
} Error;


/* Lexer functions */
void initializeLexer(const char *filename);
Token getNextToken(void);
void categorizeToken(Token *token);


/* Token checking functions */
int isKeyword(const char *str);
int isOperator(const char *str);
int isSpecialCharacter(char ch);
int isConstant(const char *str);
int isIdentifier(const char *str);


/* Error functions */
void addError(int line, const char *lexeme, const char *message);
int getErrorCount(void);
Error getError(int index);


#endif