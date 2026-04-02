/*
 * y.tab.c — Parser for Hospital Patient Triage Compiler
 * Implements the grammar defined in triage.y
 *
 * Grammar:
 *   input      → statement*
 *   statement  → patient_stmt | age_stmt | condition_stmt
 *              | bp_stmt | assign_stmt | queue_stmt | status_stmt
 */

#include "y.tab.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─── GLOBAL STATE ─── */
YYSTYPE yylval;

char current_patient[64] = "";
int  current_age         = -1;
int  condition_level     = 0;   /* 3=critical, 2=serious, 1=stable */
int  bp_level            = 0;   /* 3=high, 2=normal, 1=low */
int  ward_assigned       = 0;

int  icu_count       = 0;
int  emergency_count = 0;
int  general_count   = 0;
int  total_patients  = 0;

/* ─── LOOKAHEAD ─── */
static int lookahead = -1;

static int next_token() {
    lookahead = yylex();
    return lookahead;
}

static void consume() {
    next_token();
}

/* ─── AST PRINTER ─── */
static void ast(const char *parent, const char *child) {
    printf("  AST: (%s -> %s)\n", parent, child);
}

/* ─── AUTO-TRIAGE LOGIC ─── */
static void auto_triage() {
    if (current_patient[0] == '\0') return;
    printf("\n  [AUTO-TRIAGE] Evaluating patient: %s\n", current_patient);

    if (current_age >= 60 && condition_level == 3) {
        printf("  *** OVERRIDE: Senior + Critical -> Escalated to ICU ***\n");
        icu_count++;
        ward_assigned = 1;
        return;
    }
    if (bp_level == 3 && condition_level >= 2) {
        printf("  *** OVERRIDE: High BP + Serious/Critical -> Emergency Ward ***\n");
        emergency_count++;
        ward_assigned = 1;
        return;
    }
    if (!ward_assigned) {
        printf("  [INFO] No manual assignment; defaulting based on condition.\n");
        if (condition_level == 3) {
            printf("  => Auto-assigned to: ICU\n");
            icu_count++;
        } else if (condition_level == 2) {
            printf("  => Auto-assigned to: EMERGENCY\n");
            emergency_count++;
        } else {
            printf("  => Auto-assigned to: GENERAL\n");
            general_count++;
        }
    }
}

static void reset_patient() {
    current_patient[0] = '\0';
    current_age     = -1;
    condition_level = 0;
    bp_level        = 0;
    ward_assigned   = 0;
}

/* ─── STATEMENT PARSERS ─── */

static void parse_patient() {
    /* PATIENT NAME */
    consume(); /* eat PATIENT */
    if (lookahead != NAME) { yyerror("expected patient name"); return; }

    /* Finalise previous patient */
    if (current_patient[0] != '\0') {
        auto_triage();
        total_patients++;
    }
    reset_patient();
    strncpy(current_patient, yylval.str, 63);

    ast("patient", current_patient);
    printf("\n══════════════════════════════════════\n");
    printf("  Patient Registered: %s\n", current_patient);
    printf("══════════════════════════════════════\n");
    consume();
}

static void parse_age() {
    consume(); /* eat AGE */
    if (lookahead != NUM) { yyerror("expected age number"); return; }
    current_age = yylval.num;
    ast("age", "value");
    printf("  Age recorded: %d", current_age);
    if (current_age >= 60)      printf("  <- [SENIOR - elevated priority]\n");
    else if (current_age < 12)  printf("  <- [CHILD - elevated priority]\n");
    else                        printf("\n");
    consume();
}

static void parse_condition() {
    consume(); /* eat CONDITION */
    if (lookahead == CRITICAL) {
        condition_level = 3;
        ast("condition", "critical");
        printf("  Condition: CRITICAL !\n");
    } else if (lookahead == SERIOUS) {
        condition_level = 2;
        ast("condition", "serious");
        printf("  Condition: SERIOUS\n");
    } else if (lookahead == STABLE) {
        condition_level = 1;
        ast("condition", "stable");
        printf("  Condition: STABLE\n");
    } else {
        yyerror("expected critical | serious | stable");
        return;
    }
    consume();
}

static void parse_bp() {
    consume(); /* eat BP */
    if (lookahead == HIGH) {
        bp_level = 3;
        ast("bp", "high");
        printf("  Blood Pressure: HIGH !\n");
    } else if (lookahead == NORMAL_BP) {
        bp_level = 2;
        ast("bp", "normal");
        printf("  Blood Pressure: NORMAL\n");
    } else if (lookahead == LOW) {
        bp_level = 1;
        ast("bp", "low");
        printf("  Blood Pressure: LOW\n");
    } else {
        yyerror("expected high | normal | low");
        return;
    }
    consume();
}

static void parse_assign() {
    consume(); /* eat ASSIGN */
    if (lookahead == ICU) {
        ast("assign", "icu");
        printf("  Ward Assignment: ICU\n");
        icu_count++;
        ward_assigned = 1;
    } else if (lookahead == EMERGENCY) {
        ast("assign", "emergency");
        printf("  Ward Assignment: EMERGENCY\n");
        emergency_count++;
        ward_assigned = 1;
    } else if (lookahead == GENERAL) {
        ast("assign", "general");
        printf("  Ward Assignment: GENERAL\n");
        general_count++;
        ward_assigned = 1;
    } else {
        yyerror("expected icu | emergency | general");
        return;
    }
    consume();
}

static void parse_queue() {
    consume(); /* eat QUEUE */
    ast("queue", "report");
    printf("\n  -- Current Queue ---------------------------\n");
    printf("  ICU       : %d patient(s)\n", icu_count);
    printf("  Emergency : %d patient(s)\n", emergency_count);
    printf("  General   : %d patient(s)\n", general_count);
    printf("  -------------------------------------------\n");
}

static void parse_status() {
    consume(); /* eat STATUS */
    ast("status", "report");
    printf("\n  -- Patient Status --------------------------\n");
    if (current_patient[0] != '\0') {
        printf("  Name      : %s\n", current_patient);
        printf("  Age       : %d\n", current_age);
        printf("  Condition : %s\n",
            condition_level == 3 ? "CRITICAL" :
            condition_level == 2 ? "SERIOUS"  : "STABLE");
        printf("  BP        : %s\n",
            bp_level == 3 ? "HIGH" :
            bp_level == 2 ? "NORMAL" : "LOW");
        printf("  Assigned  : %s\n", ward_assigned ? "YES" : "PENDING");
    } else {
        printf("  No active patient.\n");
    }
    printf("  -------------------------------------------\n");
}

/* ─── MAIN PARSE LOOP ─── */
int yyparse(void) {
    next_token(); /* prime the pump */

    while (lookahead != 0) { /* 0 = EOF */
        switch (lookahead) {
            case PATIENT:   parse_patient();   break;
            case AGE:       parse_age();       break;
            case CONDITION: parse_condition(); break;
            case BP:        parse_bp();        break;
            case ASSIGN:    parse_assign();    break;
            case QUEUE:     parse_queue();     break;
            case STATUS:    parse_status();    break;
            case INVALID:
                yyerror("invalid token");
                consume();
                break;
            default:
                yyerror("unexpected token");
                consume();
                break;
        }
    }
    return 0;
}

/* ─── MAIN ─── */
int main(void) {
    printf("\n+======================================+\n");
    printf("|   Hospital Patient Triage Compiler   |\n");
    printf("+======================================+\n");
    printf("Enter triage rules (Ctrl+D to finish):\n");

    yyparse();

    /* Finalise last patient */
    if (current_patient[0] != '\0') {
        auto_triage();
        total_patients++;
    }

    /* ─── FINAL SUMMARY ─── */
    printf("\n+======================================+\n");
    printf("|        TRIAGE SUMMARY REPORT         |\n");
    printf("+======================================+\n");
    printf("  Total Patients Processed : %d\n", total_patients);
    printf("  -------------------------------------\n");
    printf("  ICU       Ward : %d patient(s)\n", icu_count);
    printf("  Emergency Ward : %d patient(s)\n", emergency_count);
    printf("  General   Ward : %d patient(s)\n", general_count);
    printf("  -------------------------------------\n");

    if (icu_count > 0)
        printf("  [!] ICU is occupied -- alert medical staff!\n");
    if (emergency_count > 0)
        printf("  [!] Emergency ward active.\n");
    if (icu_count == 0 && emergency_count == 0)
        printf("  [OK] No critical cases at this time.\n");

    printf("+======================================+\n\n");
    return 0;
}

int yyerror(const char *s) {
    printf("  [Syntax Error] %s\n", s);
    return 0;
}
