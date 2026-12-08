// <keywords.h>::
#pragma once

extern char *keywordlist[];
int iskeyword(const char* identifier);

enum _KEYWORD_TOKENS
{
    BEGIN = 0x10000,
    IF,
    THEN,
    ELSE,
    WHILE,
    DO,
    REPEAT,
    UNTIL,
    NOT,
    OR,
    DIV,
    MOD,
    AND,
    TRUE,
    FALSE,
    PROGRAM,
    PROCEDURE,
    FUNCTION,
    VAR,
    INTEGER,
    REAL,
    DOUBLE,
    BOOLEAN,
    END,
};
