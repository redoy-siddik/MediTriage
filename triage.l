%{
#include "y.tab.h"
#include <stdlib.h>
#include <string.h>
%}

%option caseless
%option noyywrap

%%

"patient"           return PATIENT;
"age"               return AGE;
"condition"         return CONDITION;
"bp"                return BP;
"assign"            return ASSIGN;
"queue"             return QUEUE;
"status"            return STATUS;

"critical"          return CRITICAL;
"serious"           return SERIOUS;
"stable"            return STABLE;

"high"              return HIGH;
"normal"            return NORMAL_BP;
"low"               return LOW;

"icu"               return ICU;
"emergency"         return EMERGENCY;
"general"           return GENERAL;

[0-9]+              { yylval.num = atoi(yytext); return NUM; }
[a-zA-Z][a-zA-Z0-9_]* { strncpy(yylval.str, yytext, 63); yylval.str[63] = '\0'; return NAME; }

[ \t\n]             ;
.                   return INVALID;

%%
