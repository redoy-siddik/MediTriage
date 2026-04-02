/* y.tab.h — token definitions for Hospital Triage Compiler */

#ifndef Y_TAB_H
#define Y_TAB_H

/* Token types */
typedef enum {
    PATIENT   = 258,
    AGE       = 259,
    CONDITION = 260,
    BP        = 261,
    ASSIGN    = 262,
    QUEUE     = 263,
    STATUS    = 264,
    CRITICAL  = 265,
    SERIOUS   = 266,
    STABLE    = 267,
    HIGH      = 268,
    NORMAL_BP = 269,
    LOW       = 270,
    ICU       = 271,
    EMERGENCY = 272,
    GENERAL   = 273,
    NUM       = 274,
    NAME      = 275,
    INVALID   = 276
} TokenType;

typedef union {
    int  num;
    char str[64];
} YYSTYPE;

extern YYSTYPE yylval;

int yyparse(void);
int yylex(void);
int yyerror(const char *s);

#endif /* Y_TAB_H */
