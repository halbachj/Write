# Spec Delta

## Purpose

Define a gesture-created CAS section in a note: a resizable, translucent region
that holds typed cells evaluated in order, whose results are derived and whose
expressions are the persisted source of truth.

## ADDED Requirements

### Requirement: Gesture creates a section only on confirmation

The app SHALL recognize the one-stroke CAS shape (a loop at the corner of an
upside-down L) when the stroke ends, SHALL ask for confirmation, and SHALL create
a section only after the user confirms. Ordinary ink that does not match the shape
SHALL remain ordinary ink.

#### Scenario: Confirmed gesture

- **WHEN** the user draws the CAS shape and confirms the prompt
- **THEN** a CAS section is created and the drawn stroke remains in the note

#### Scenario: Dismissed or non-matching stroke

- **WHEN** the user dismisses the prompt, or draws a stroke that does not match the shape
- **THEN** no section is created and the stroke behaves as ordinary ink

### Requirement: Section geometry and region

The section region SHALL be the axis-aligned bounding box of the drawn stroke. The
region SHALL be shown as a light, translucent gray box around the shape so the user
knows where equations are valid.

#### Scenario: Box appears

- **WHEN** a section is created
- **THEN** a translucent box covers the stroke's bounding box
- **AND** the drawn shape remains visible

### Requirement: Corner menu and resize

Pressing the corner of the L SHALL open a section menu and offer resizing; the
adjusted geometry SHALL persist.

#### Scenario: Resize the section

- **WHEN** the user presses the corner and chooses resize, then drags
- **THEN** the box and its evaluation region change size
- **AND** the new geometry is kept on save/reopen

### Requirement: Typed cells, evaluated in order

The section SHALL hold typed cells, one per visible line, and SHALL evaluate them
top to bottom with a shared variable environment, so a later cell may use a
variable defined by an earlier one.

#### Scenario: Definition then use

- **WHEN** an early cell is `a=2` and the next cell is `a^2`
- **THEN** the second cell evaluates to `4`

#### Scenario: Edit re-evaluates

- **WHEN** an earlier cell changes
- **THEN** it and later cells are re-evaluated against the updated environment

### Requirement: Derived results, never authoritative

Each cell SHALL show its derived result below the expression, and SHALL reserve
that space while a longer computation runs so the user does not write there. The
result SHALL be treated as derived data; the expression SHALL remain the source of
truth.

#### Scenario: Result appears below

- **WHEN** a cell is evaluated
- **THEN** its result appears below the expression in a reserved area

#### Scenario: Evaluation fails

- **WHEN** a cell cannot be parsed or evaluated
- **THEN** the expression is kept and an explicit error is shown in the result area

### Requirement: Recompute on load

On opening a document, section cells SHALL be re-evaluated from their stored
expressions; stored results SHALL NOT be presented as authoritative when they
disagree with a fresh evaluation.

#### Scenario: Reopen a document

- **WHEN** a saved document with a CAS section is reopened
- **THEN** the section and cell expressions are restored and results are recomputed
- **AND** no result is lost silently if recomputation fails; it is shown as an error

### Requirement: Persistence and export

The section geometry and cell expressions SHALL be stored in an SVG-compatible
way, and unknown attributes/content SHALL be preserved. The section, box, and
derived results SHALL appear in the rendered page and in PDF/HTML/SVG exports.

#### Scenario: Save and export

- **WHEN** a document with a section is saved and exported
- **THEN** the shape, box, expressions, and derived results are present in the export
- **AND** reopening the document restores the expressions and recomputes results

#### Scenario: Older reader

- **WHEN** a reader that does not understand the section metadata opens the document
- **THEN** the drawn shape and any ordinary content remain visible
- **AND** unknown metadata is preserved rather than discarded

### Requirement: Preservation and non-interference

Creating, editing, resizing, or deleting a section SHALL NOT discard ink, existing
content, metadata, or unrelated sections, and SHALL be undoable where the app
supports undo for that action.

#### Scenario: Ordinary writing elsewhere

- **WHEN** the user writes outside the section
- **THEN** the section and the ordinary ink are unaffected by each other

### Requirement: Bounded, non-blocking evaluation

Cell evaluation SHALL run off the UI/input thread with bounds and cancellation of
stale results, so a long computation does not block writing.

#### Scenario: Long computation

- **WHEN** a cell takes long to evaluate
- **THEN** the UI stays responsive and the result area shows progress or a timeout
