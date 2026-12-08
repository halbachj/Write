# Spec Delta

## Purpose

Define an offline, native typed-expression calculator that parses a written
expression, applies one explicitly chosen symbolic or numeric operation, and
shows a preview without modifying the note.

## ADDED Requirements

### Requirement: Typed expression input and parsing

The calculator SHALL accept a typed expression in a documented syntax and SHALL
either produce an internal expression tree or report a clear parse error. It
SHALL NOT crash or evaluate partially parsed input.

#### Scenario: Valid expression

- **WHEN** the user enters a syntactically valid expression and requests an operation
- **THEN** the expression is parsed and the chosen operation is applied

#### Scenario: Invalid expression

- **WHEN** the user enters an expression that cannot be parsed
- **THEN** a human-readable parse error is shown
- **AND** no evaluation result is presented

### Requirement: Explicit operation set

The calculator SHALL apply only an operation the user explicitly selects from a
defined set (evaluate, simplify, expand, factor, differentiate, integrate, solve,
and substitute). An operation the engine does not support SHALL report that
clearly instead of returning a misleading result.

#### Scenario: Choose an operation

- **WHEN** the user selects an operation and runs it
- **THEN** the result corresponds to that operation on the entered expression

#### Scenario: Unsupported operation

- **WHEN** the selected operation is unavailable for the expression
- **THEN** the calculator reports it as unsupported or an error
- **AND** does not display a fabricated or partially correct result

### Requirement: Non-destructive preview

The calculator SHALL display results as a preview and SHALL NOT modify the
document, ink, metadata, or saved file in this increment.

#### Scenario: Preview then dismiss

- **WHEN** the user runs an operation and then closes the calculator
- **THEN** the open note is unchanged
- **AND** no undo entry, ink, or stored metadata was added

### Requirement: Offline native computation

Computation SHALL run in-process using an embedded C++ engine, with no network
access and no external service.

#### Scenario: No network available

- **WHEN** the machine has no network connection
- **THEN** parsing and all supported operations still work

### Requirement: Responsive and bounded execution

Computation SHALL run off the UI/input thread and SHALL be cancellable, with
bounds on time and input size so the pen/UI path is not blocked.

#### Scenario: Long-running or large input

- **WHEN** an operation takes too long or the input exceeds the size limit
- **THEN** it can be cancelled or is stopped at the bound
- **AND** the UI remains responsive and reports the outcome

### Requirement: Deterministic, tested behavior

Results for a given expression and operation SHALL be deterministic and covered
by synthetic-expression tests; no private note content is used as a fixture.

#### Scenario: Regression test

- **WHEN** the adapter tests run on synthetic expressions
- **THEN** each documented operation returns the expected result or expected error
- **AND** the test run requires no network or user data

### Requirement: Documented usage and limitations

The repository SHALL document the supported syntax and operations, and SHALL NOT
claim recognition, document insertion, or reactive recomputation in this
increment.

#### Scenario: User reads the documentation

- **WHEN** a user opens the calculator documentation
- **THEN** they can see the accepted syntax, the available operations, and the
  preview-only limitation
