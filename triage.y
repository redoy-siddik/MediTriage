%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int yylex(void);
int yyerror(const char *s);

/* ─── GLOBAL STATE ─── */
char current_patient[64] = "";
int  current_age        = -1;
int  condition_level    = 0;   /* 3=critical, 2=serious, 1=stable */
int  bp_level           = 0;   /* 3=high, 2=normal, 1=low */
int  ward_assigned      = 0;

int  icu_count      = 0;
int  emergency_count = 0;
int  general_count  = 0;
int  total_patients = 0;

/* ─── AST PRINTER ─── */
void ast(const char *parent, const char *child) {
    printf("  AST: (%s -> %s)\n", parent, child);
}

/* ─── AUTO-TRIAGE LOGIC ─── */
void auto_triage() {
    if (current_patient[0] == '\0') return;

    printf("\n  [AUTO-TRIAGE] Evaluating patient: %s\n", current_patient);

    /* Senior + critical → ICU override */
    if (current_age >= 60 && condition_level == 3) {
        printf("  *** OVERRIDE: Senior + Critical → Escalated to ICU ***\n");
        icu_count++;
        ward_assigned = 1;
        return;
    }

    /* High BP + critical/serious → Emergency */
    if (bp_level == 3 && condition_level >= 2) {
        printf("  *** OVERRIDE: High BP + Serious/Critical → Emergency Ward ***\n");
        emergency_count++;
        ward_assigned = 1;
        return;
    }

    if (!ward_assigned) {
        printf("  [INFO] No manual assignment yet; defaulting based on condition.\n");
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

/* ─── RESET per patient ─── */
void reset_patient() {
    current_patient[0] = '\0';
    current_age    = -1;
    condition_level = 0;
    bp_level        = 0;
    ward_assigned   = 0;
}
%}

/* ─── UNION FOR TOKEN VALUES ─── */
%union {
    int  num;
    char str[64];
}

/* ─── TOKENS ─── */
%token PATIENT AGE CONDITION BP ASSIGN QUEUE STATUS
%token CRITICAL SERIOUS STABLE
%token HIGH NORMAL_BP LOW
%token ICU EMERGENCY GENERAL
%token INVALID
%token <num> NUM
%token <str> NAME

%%

/* ─── TOP LEVEL ─── */
input:
      /* empty */
    | input statement
;

statement:
      patient_stmt
    | age_stmt
    | condition_stmt
    | bp_stmt
    | assign_stmt
    | queue_stmt
    | status_stmt
;

/* ─── 1. PATIENT ─── */
patient_stmt:
    PATIENT NAME {
        /* Finalise previous patient before starting new one */
        if (current_patient[0] != '\0') {
            auto_triage();
            total_patients++;
        }
        reset_patient();
        strncpy(current_patient, $2, 63);
        ast("patient", current_patient);
        printf("\n══════════════════════════════════════\n");
        printf("  Patient Registered: %s\n", current_patient);
        printf("══════════════════════════════════════\n");
    }
;

/* ─── 2. AGE ─── */
age_stmt:
    AGE NUM {
        current_age = $2;
        ast("age", "value");
        printf("  Age recorded: %d", current_age);
        if (current_age >= 60)
            printf("  ← [SENIOR — elevated priority]\n");
        else if (current_age < 12)
            printf("  ← [CHILD — elevated priority]\n");
        else
            printf("\n");
    }
;

/* ─── 3. CONDITION ─── */
condition_stmt:
    CONDITION CRITICAL {
        condition_level = 3;
        ast("condition", "critical");
        printf("  Condition: CRITICAL ⚠\n");
    }
  | CONDITION SERIOUS {
        condition_level = 2;
        ast("condition", "serious");
        printf("  Condition: SERIOUS\n");
    }
  | CONDITION STABLE {
        condition_level = 1;
        ast("condition", "stable");
        printf("  Condition: STABLE ✓\n");
    }
;

/* ─── 4. BLOOD PRESSURE ─── */
bp_stmt:
    BP HIGH {
        bp_level = 3;
        ast("bp", "high");
        printf("  Blood Pressure: HIGH ⚠\n");
    }
  | BP NORMAL_BP {
        bp_level = 2;
        ast("bp", "normal");
        printf("  Blood Pressure: NORMAL\n");
    }
  | BP LOW {
        bp_level = 1;
        ast("bp", "low");
        printf("  Blood Pressure: LOW\n");
    }
;

/* ─── 5. MANUAL WARD ASSIGNMENT ─── */
assign_stmt:
    ASSIGN ICU {
        ast("assign", "icu");
        printf("  Ward Assignment: ICU\n");
        icu_count++;
        ward_assigned = 1;
    }
  | ASSIGN EMERGENCY {
        ast("assign", "emergency");
        printf("  Ward Assignment: EMERGENCY\n");
        emergency_count++;
        ward_assigned = 1;
    }
  | ASSIGN GENERAL {
        ast("assign", "general");
        printf("  Ward Assignment: GENERAL\n");
        general_count++;
        ward_assigned = 1;
    }
;

/* ─── 6. QUEUE QUERY ─── */
queue_stmt:
    QUEUE {
        ast("queue", "report");
        printf("\n  ── Current Queue ──────────────────\n");
        printf("  ICU       : %d patient(s)\n", icu_count);
        printf("  Emergency : %d patient(s)\n", emergency_count);
        printf("  General   : %d patient(s)\n", general_count);
        printf("  ───────────────────────────────────\n");
    }
;

/* ─── 7. STATUS QUERY ─── */
status_stmt:
    STATUS {
        ast("status", "report");
        printf("\n  ── Patient Status ─────────────────\n");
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
        printf("  ───────────────────────────────────\n");
    }
;

%%

/* ─── MAIN ─── */
int main() {
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║   Hospital Patient Triage Compiler   ║\n");
    printf("╚══════════════════════════════════════╝\n");
    printf("Enter triage rules (Ctrl+D to finish):\n");

    yyparse();

    /* Finalise last patient */
    if (current_patient[0] != '\0') {
        auto_triage();
        total_patients++;
    }

    /* ─── FINAL SUMMARY ─── */
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║          TRIAGE SUMMARY REPORT       ║\n");
    printf("╚══════════════════════════════════════╝\n");
    printf("  Total Patients Processed : %d\n", total_patients);
    printf("  ─────────────────────────────────────\n");
    printf("  ICU       Ward : %d patient(s)\n", icu_count);
    printf("  Emergency Ward : %d patient(s)\n", emergency_count);
    printf("  General   Ward : %d patient(s)\n", general_count);
    printf("  ─────────────────────────────────────\n");

    if (icu_count > 0)
        printf("  ⚠  ICU is occupied — alert medical staff!\n");
    if (emergency_count > 0)
        printf("  ⚠  Emergency ward active.\n");
    if (icu_count == 0 && emergency_count == 0)
        printf("  ✓  No critical cases at this time.\n");

    printf("══════════════════════════════════════\n\n");
    return 0;
}

int yyerror(const char *s) {
    printf("  [Syntax Error] %s\n", s);
    return 0;
}
