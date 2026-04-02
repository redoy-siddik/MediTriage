# Hospital Patient Triage Compiler

## Project Overview

A Lex + Yacc (Flex/Bison) based compiler that parses a domain-specific
language (DSL) for hospital patient triage. It tokenizes patient data
inputs, applies priority rules, assigns patients to wards, and generates
a full triage summary report.

---

## Files

| File         | Description                                      |
|--------------|--------------------------------------------------|
| `triage.l`   | Lex source — defines all tokens                  |
| `triage.y`   | Yacc source — defines grammar and triage logic   |
| `lex.yy.c`   | Pre-generated C lexer (from triage.l)            |
| `y.tab.c`    | Pre-generated C parser (from triage.y)           |
| `y.tab.h`    | Token definitions header                         |
| `input.txt`  | Sample triage input                              |
| `Makefile`   | Build instructions                               |

---

## DSL Syntax

```
patient <Name>
age <number>
condition critical | serious | stable
bp high | normal | low
assign icu | emergency | general
queue
status
```

### Example Input
```
patient Alice
age 67
condition critical
bp high
assign icu

patient Bob
age 34
condition serious
bp normal
```

---

## Triage Rules (Priority Logic)

| Rule                              | Action                   |
|-----------------------------------|--------------------------|
| Senior (age ≥ 60) + Critical      | OVERRIDE → ICU           |
| Child  (age < 12)                 | Elevated priority flag   |
| High BP + Serious/Critical        | OVERRIDE → Emergency     |
| Manual `assign` keyword           | Respected as-is          |
| No assignment + Critical          | Auto → ICU               |
| No assignment + Serious           | Auto → Emergency         |
| No assignment + Stable            | Auto → General           |

---

## How to Build

### Option A — With Flex & Bison installed
```bash
make
```

### Option B — Directly with GCC (pre-generated files included)
```bash
gcc -Wall -o triage lex.yy.c y.tab.c
```

---

## How to Run

```bash
# From a file
./triage < input.txt

# Interactive mode
./triage
```

---

## Sample Output

```
+======================================+
|   Hospital Patient Triage Compiler   |
+======================================+

══════════════════════════════════════
  Patient Registered: Alice
══════════════════════════════════════
  Age recorded: 67  <- [SENIOR - elevated priority]
  Condition: CRITICAL !
  Blood Pressure: HIGH !
  Ward Assignment: ICU

  [AUTO-TRIAGE] Evaluating patient: Alice
  *** OVERRIDE: Senior + Critical -> Escalated to ICU ***

+======================================+
|        TRIAGE SUMMARY REPORT         |
+======================================+
  Total Patients Processed : 4
  ICU       Ward : 3 patient(s)
  Emergency Ward : 1 patient(s)
  General   Ward : 1 patient(s)
  [!] ICU is occupied -- alert medical staff!
+======================================+
```

---

## Tools Used

- **Lex / Flex** — Lexical analysis (tokenizer)
- **Yacc / Bison** — Syntax analysis (parser + grammar rules)
- **C** — Implementation language
