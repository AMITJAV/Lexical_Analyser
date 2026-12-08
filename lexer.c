#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "lexer.h"

static const char *keywords[MAX_KEYWORDS] =
{
    "int", "float", "return", "if", "else", "while", "for", "do",
    "break", "continue", "char", "double", "void", "switch",
    "case", "default", "const", "static", "sizeof", "struct"
};

static const char *operators = "+-*/%=!<>|&";
static const char *specialCharacters = ",;{}()[]";

static FILE *fp = NULL;
static int lineNumber = 1;
static Error errors[MAX_ERRORS];
static int errorCount = 0;

void initializeLexer(const char *filename)
{
    fp = fopen(filename, "r");

    if (fp == NULL)
    {
        perror("Error in reading");
        exit(1);
    }

    lineNumber = 1;
    errorCount = 0;

    printf("File opened successfully: %s\n", filename);
}

void addError(int line, const char *lexeme, const char *message)
{
    if (errorCount >= MAX_ERRORS)
        return;

    errors[errorCount].line = line;
    strcpy(errors[errorCount].lexeme, lexeme);
    strcpy(errors[errorCount].message, message);
    errorCount++;
}

int getErrorCount(void)
{
    return errorCount;
}

Error getError(int index)
{
    return errors[index];
}

Token getNextToken(void)
{
    Token token;
    char ch;
    int i = 0;

    token.lexeme[0] = '\0';
    token.type = UNKNOWN;
    token.line = lineNumber;

    do
    {
        ch = fgetc(fp);

        if (ch == EOF)
        {
            token.type = END_OF_FILE;
            token.line = lineNumber;
            return token;
        }

        if (ch == '\n')
            lineNumber++;

    } while (ch == ' ' || ch == '\t' || ch == '\n');

    token.line = lineNumber;

    if (ch == '#')
    {
        token.lexeme[i++] = ch;

        while ((ch = fgetc(fp)) != EOF && ch != '\n')
        {
            if (i < MAX_TOKEN_SIZE - 1)
                token.lexeme[i++] = ch;
        }

        token.lexeme[i] = '\0';
        token.type = PREPROCESSOR;

        if (ch == '\n')
            lineNumber++;

        return token;
    }

    if (isalpha((unsigned char)ch) || ch == '_')
    {
        token.lexeme[i++] = ch;

        while ((ch = fgetc(fp)) != EOF)
        {
            if (isalnum((unsigned char)ch) || ch == '_')
            {
                if (i < MAX_TOKEN_SIZE - 1)
                    token.lexeme[i++] = ch;
            }
            else
            {
                break;
            }
        }

        token.lexeme[i] = '\0';

        if (ch != EOF)
            ungetc(ch, fp);

        categorizeToken(&token);
        return token;
    }

    if (isdigit((unsigned char)ch))
    {
        int hasDecimal = 0;

        token.lexeme[i++] = ch;

        if (ch == '0')
        {
            int next = fgetc(fp);

            if (next == 'b' || next == 'B')
            {
                int valid = 1;

                token.lexeme[i++] = (char)next;

                while ((ch = fgetc(fp)) != EOF &&
                       (isalnum((unsigned char)ch) || ch == '_'))
                {
                    if (i < MAX_TOKEN_SIZE - 1)
                        token.lexeme[i++] = ch;

                    if (ch != '0' && ch != '1')
                        valid = 0;
                }

                token.lexeme[i] = '\0';

                if (i <= 2)
                    valid = 0;

                if (valid)
                    token.type = CONSTANT;
                else
                {
                    addError(token.line, token.lexeme,
                             "Invalid binary number");
                    token.type = UNKNOWN;
                }

                if (ch != EOF)
                    ungetc(ch, fp);

                return token;
            }

            if (next == 'x' || next == 'X')
            {
                int valid = 1;

                token.lexeme[i++] = (char)next;

                while ((ch = fgetc(fp)) != EOF &&
                       (isalnum((unsigned char)ch) || ch == '_'))
                {
                    if (i < MAX_TOKEN_SIZE - 1)
                        token.lexeme[i++] = ch;

                    if (!isxdigit((unsigned char)ch))
                        valid = 0;
                }

                token.lexeme[i] = '\0';

                if (i <= 2)
                    valid = 0;

                if (valid)
                    token.type = CONSTANT;
                else
                {
                    addError(token.line, token.lexeme,
                             "Invalid hexadecimal number");
                    token.type = UNKNOWN;
                }

                if (ch != EOF)
                    ungetc(ch, fp);

                return token;
            }

            if (next != EOF)
            {
                if (isdigit((unsigned char)next))
                {
                    int valid = 1;

                    token.lexeme[i++] = (char)next;

                    while ((ch = fgetc(fp)) != EOF &&
                           (isdigit((unsigned char)ch) ||
                            isalpha((unsigned char)ch) ||
                            ch == '_'))
                    {
                        if (i < MAX_TOKEN_SIZE - 1)
                            token.lexeme[i++] = ch;

                        if (!(ch >= '0' && ch <= '7'))
                            valid = 0;
                    }

                    token.lexeme[i] = '\0';

                    if (valid)
                        token.type = CONSTANT;
                    else
                    {
                        addError(token.line, token.lexeme,
                                 "Invalid octal number");
                        token.type = UNKNOWN;
                    }

                    if (ch != EOF)
                        ungetc(ch, fp);

                    return token;
                }

                ungetc(next, fp);
            }
        }

        while ((ch = fgetc(fp)) != EOF)
        {
            if (isdigit((unsigned char)ch))
            {
                if (i < MAX_TOKEN_SIZE - 1)
                    token.lexeme[i++] = ch;
            }
            else if (ch == '.' && hasDecimal == 0)
            {
                hasDecimal = 1;

                if (i < MAX_TOKEN_SIZE - 1)
                    token.lexeme[i++] = ch;
            }
            else if (isalpha((unsigned char)ch) || ch == '_')
            {
                if (i < MAX_TOKEN_SIZE - 1)
                    token.lexeme[i++] = ch;

                while ((ch = fgetc(fp)) != EOF &&
                       (isalnum((unsigned char)ch) || ch == '_'))
                {
                    if (i < MAX_TOKEN_SIZE - 1)
                        token.lexeme[i++] = ch;
                }

                token.lexeme[i] = '\0';

                if (isdigit((unsigned char)token.lexeme[0]))
                {
                    addError(token.line, token.lexeme,
                             "Identifier cannot start with a number");
                }
                else
                {
                    addError(token.line, token.lexeme,
                             "Invalid decimal number");
                }

                token.type = UNKNOWN;

                if (ch != EOF)
                    ungetc(ch, fp);

                return token;
            }
            else
            {
                break;
            }
        }

        token.lexeme[i] = '\0';

        if (ch != EOF)
            ungetc(ch, fp);

        token.type = CONSTANT;
        return token;
    }

    if (ch == '"')
    {
        int closed = 0;

        token.lexeme[i++] = ch;

        while ((ch = fgetc(fp)) != EOF)
        {
            if (i < MAX_TOKEN_SIZE - 1)
                token.lexeme[i++] = ch;

            if (ch == '"')
            {
                closed = 1;
                break;
            }

            if (ch == '\n')
            {
                lineNumber++;
                break;
            }
        }

        token.lexeme[i] = '\0';

        if (closed)
            token.type = CONSTANT;
        else
        {
            addError(token.line, token.lexeme,
                     "Unterminated string");
            token.type = UNKNOWN;
        }

        return token;
    }

    if (ch == '\'')
    {
        int closed = 0;

        token.lexeme[i++] = ch;

        while ((ch = fgetc(fp)) != EOF)
        {
            if (i < MAX_TOKEN_SIZE - 1)
                token.lexeme[i++] = ch;

            if (ch == '\'')
            {
                closed = 1;
                break;
            }

            if (ch == '\n')
            {
                lineNumber++;
                break;
            }
        }

        token.lexeme[i] = '\0';

        if (closed)
            token.type = CONSTANT;
        else
        {
            addError(token.line, token.lexeme,
                     "Unterminated character constant");
            token.type = UNKNOWN;
        }

        return token;
    }

    if (ch == '/')
    {
        char next = fgetc(fp);

        if (next == '/')
        {
            while ((ch = fgetc(fp)) != EOF)
            {
                if (ch == '\n')
                {
                    lineNumber++;
                    break;
                }
            }

            return getNextToken();
        }

        if (next == '*')
        {
            char prev = '\0';
            int closed = 0;

            while ((ch = fgetc(fp)) != EOF)
            {
                if (ch == '\n')
                    lineNumber++;

                if (prev == '*' && ch == '/')
                {
                    closed = 1;
                    break;
                }

                prev = ch;
            }

            if (!closed)
            {
                addError(token.line, "/*",
                         "Unterminated comment");

                token.lexeme[0] = '/';
                token.lexeme[1] = '*';
                token.lexeme[2] = '\0';
                token.type = UNKNOWN;

                return token;
            }

            return getNextToken();
        }

        if (next != EOF)
            ungetc(next, fp);

        token.lexeme[0] = '/';
        token.lexeme[1] = '\0';
        token.type = OPERATOR;

        return token;
    }

    if (strchr(operators, ch) != NULL)
    {
        char next = fgetc(fp);

        if ((ch == '=' && next == '=') ||
            (ch == '!' && next == '=') ||
            (ch == '<' && next == '=') ||
            (ch == '>' && next == '=') ||
            (ch == '+' && next == '+') ||
            (ch == '-' && next == '-') ||
            (ch == '+' && next == '=') ||
            (ch == '-' && next == '=') ||
            (ch == '*' && next == '=') ||
            (ch == '/' && next == '=') ||
            (ch == '&' && next == '&') ||
            (ch == '|' && next == '|'))
        {
            token.lexeme[0] = ch;
            token.lexeme[1] = next;
            token.lexeme[2] = '\0';
            token.type = OPERATOR;

            return token;
        }

        if (next != EOF)
            ungetc(next, fp);

        token.lexeme[0] = ch;
        token.lexeme[1] = '\0';
        token.type = OPERATOR;

        return token;
    }

    if (isSpecialCharacter(ch))
    {
        token.lexeme[0] = ch;
        token.lexeme[1] = '\0';
        token.type = SPECIAL_CHARACTER;

        return token;
    }

    token.lexeme[0] = ch;
    token.lexeme[1] = '\0';
    token.type = UNKNOWN;

    addError(lineNumber, token.lexeme,
             "Invalid character");

    return token;
}

void categorizeToken(Token *token)
{
    if (isKeyword(token->lexeme))
        token->type = KEYWORD;
    else if (isOperator(token->lexeme))
        token->type = OPERATOR;
    else if (isConstant(token->lexeme))
        token->type = CONSTANT;
    else if (isIdentifier(token->lexeme))
        token->type = IDENTIFIER;
    else if (isSpecialCharacter(token->lexeme[0]))
        token->type = SPECIAL_CHARACTER;
    else
        token->type = UNKNOWN;
}

int isKeyword(const char *str)
{
    int i;

    for (i = 0; i < MAX_KEYWORDS; i++)
    {
        if (strcmp(str, keywords[i]) == 0)
            return 1;
    }

    return 0;
}

int isOperator(const char *str)
{
    if (str[0] != '\0' &&
        str[1] == '\0' &&
        strchr(operators, str[0]) != NULL)
        return 1;

    if (strcmp(str, "==") == 0 ||
        strcmp(str, "!=") == 0 ||
        strcmp(str, "<=") == 0 ||
        strcmp(str, ">=") == 0 ||
        strcmp(str, "++") == 0 ||
        strcmp(str, "--") == 0 ||
        strcmp(str, "+=") == 0 ||
        strcmp(str, "-=") == 0 ||
        strcmp(str, "*=") == 0 ||
        strcmp(str, "/=") == 0 ||
        strcmp(str, "&&") == 0 ||
        strcmp(str, "||") == 0)
        return 1;

    return 0;
}

int isSpecialCharacter(char ch)
{
    return strchr(specialCharacters, ch) != NULL;
}

int isConstant(const char *str)
{
    int i;
    int hasDecimal = 0;

    if (str[0] == '\0')
        return 0;

    if (str[0] == '0' &&
        (str[1] == 'b' || str[1] == 'B'))
    {
        if (str[2] == '\0')
            return 0;

        for (i = 2; str[i] != '\0'; i++)
        {
            if (str[i] != '0' && str[i] != '1')
                return 0;
        }

        return 1;
    }

    if (str[0] == '0' &&
        (str[1] == 'x' || str[1] == 'X'))
    {
        if (str[2] == '\0')
            return 0;

        for (i = 2; str[i] != '\0'; i++)
        {
            if (!isxdigit((unsigned char)str[i]))
                return 0;
        }

        return 1;
    }

    if (str[0] == '0' &&
        isdigit((unsigned char)str[1]))
    {
        for (i = 1; str[i] != '\0'; i++)
        {
            if (str[i] < '0' || str[i] > '7')
                return 0;
        }

        return 1;
    }

    for (i = 0; str[i] != '\0'; i++)
    {
        if (isdigit((unsigned char)str[i]))
            continue;

        if (str[i] == '.' && hasDecimal == 0)
        {
            hasDecimal = 1;
            continue;
        }

        return 0;
    }

    return 1;
}

int isIdentifier(const char *str)
{
    int i;

    if (!(isalpha((unsigned char)str[0]) ||
          str[0] == '_'))
        return 0;

    for (i = 1; str[i] != '\0'; i++)
    {
        if (!(isalnum((unsigned char)str[i]) ||
              str[i] == '_'))
            return 0;
    }

    return 1;
}