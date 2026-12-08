#include <stdio.h>
#include <string.h>
#include "lexer.h"

#define MAX_BRACKETS 500

const char *getTokenTypeName(TokenType type)
{
    switch (type)
    {
        case KEYWORD:
            return "KEYWORD";
        case OPERATOR:
            return "OPERATOR";
        case SPECIAL_CHARACTER:
            return "SPECIAL_CHARACTER";
        case CONSTANT:
            return "CONSTANT";
        case IDENTIFIER:
            return "IDENTIFIER";
        case PREPROCESSOR:
            return "PREPROCESSOR";
        case UNKNOWN:
            return "UNKNOWN";
        case END_OF_FILE:
            return "END_OF_FILE";
        default:
            return "UNKNOWN";
    }
}

int isOpeningBracket(char ch)
{
    return (ch == '(' || ch == '{' || ch == '[');
}

int isClosingBracket(char ch)
{
    return (ch == ')' || ch == '}' || ch == ']');
}

int isMatchingBracket(char open, char close)
{
    if (open == '(' && close == ')')
        return 1;

    if (open == '{' && close == '}')
        return 1;

    if (open == '[' && close == ']')
        return 1;

    return 0;
}

int main(int argc, char *argv[])
{
    Token tokens[MAX_TOKENS];
    Token bracketStack[MAX_BRACKETS];

    int tokenCount = 0;
    int bracketTop = -1;
    int i;

    if (argc != 2)
    {
        printf("Usage: %s <source_file>\n", argv[0]);
        return 1;
    }

    printf("File name: %s\n", argv[1]);

    initializeLexer(argv[1]);

    while (tokenCount < MAX_TOKENS)
    {
        tokens[tokenCount] = getNextToken();

        if (tokens[tokenCount].type == END_OF_FILE)
            break;

        if (tokens[tokenCount].type == SPECIAL_CHARACTER)
        {
            char ch = tokens[tokenCount].lexeme[0];

            if (isOpeningBracket(ch))
            {
                if (bracketTop < MAX_BRACKETS - 1)
                {
                    bracketTop++;
                    bracketStack[bracketTop] = tokens[tokenCount];
                }
            }
            else if (isClosingBracket(ch))
            {
                if (bracketTop == -1)
                {
                    addError(tokens[tokenCount].line,
                             tokens[tokenCount].lexeme,
                             "Unmatched closing bracket");
                }
                else if (!isMatchingBracket(
                            bracketStack[bracketTop].lexeme[0], ch))
                {
                    char message[100];

                    sprintf(message,
                            "Mismatched bracket, expected '%c'",
                            bracketStack[bracketTop].lexeme[0] == '('
                            ? ')'
                            : bracketStack[bracketTop].lexeme[0] == '{'
                            ? '}'
                            : ']');

                    addError(tokens[tokenCount].line,
                             tokens[tokenCount].lexeme,
                             message);

                    bracketTop--;
                }
                else
                {
                    if (ch == ']' &&
                        bracketStack[bracketTop].line !=
                        tokens[tokenCount].line)
                    {
                        addError(tokens[tokenCount].line,
                                 tokens[tokenCount].lexeme,
                                 "Square brackets must be opened and closed on the same line");
                    }

                    bracketTop--;
                }
            }
        }

        tokenCount++;
    }

    while (bracketTop >= 0)
    {
        char openBracket = bracketStack[bracketTop].lexeme[0];
        char message[100];

        if (openBracket == '[')
        {
            sprintf(message,
                    "Unmatched opening bracket '['");
        }
        else if (openBracket == '(')
        {
            sprintf(message,
                    "Unmatched opening bracket '('");
        }
        else
        {
            sprintf(message,
                    "Unmatched opening bracket '{'");
        }

        addError(bracketStack[bracketTop].line,
                 bracketStack[bracketTop].lexeme,
                 message);

        bracketTop--;
    }

    printf("\n");
    printf("===============================================================\n");
    printf("                     LEXICAL ANALYZER\n");
    printf("===============================================================\n");

    printf("%-8s %-20s %-25s\n",
           "Line",
           "Lexeme",
           "Token Type");

    printf("---------------------------------------------------------------\n");

    for (i = 0; i < tokenCount; i++)
    {
        printf("%-8d %-20s %-25s\n",
               tokens[i].line,
               tokens[i].lexeme,
               getTokenTypeName(tokens[i].type));
    }

    printf("---------------------------------------------------------------\n");
    printf("Total Tokens : %d\n", tokenCount);
    printf("===============================================================\n");

    printf("\n");
    printf("===============================================================\n");
    printf("                       ERROR REPORT\n");
    printf("===============================================================\n");

    printf("%-8s %-20s %-40s\n",
           "Line",
           "Lexeme",
           "Error");

    printf("---------------------------------------------------------------\n");

    for (i = 0; i < getErrorCount(); i++)
    {
        Error error = getError(i);

        printf("%-8d %-20s %-40s\n",
               error.line,
               error.lexeme,
               error.message);
    }

    printf("---------------------------------------------------------------\n");
    printf("Total Errors : %d\n", getErrorCount());
    printf("===============================================================\n");

    return 0;
}