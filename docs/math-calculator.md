# Math Calculator (typed expressions)

A preview-only, offline calculator for typed expressions. It uses the embedded
Giac engine and never modifies the open note.

Open it from **Document → Math Calculator...** (shortcut `Ctrl+M`).

## Fields

- **Expression** — the expression or equation, for example `x^2+2*x+1`.
- **Operation** — what to do with it.
- **Variable** — the variable for differentiate, integrate, solve, and substitute
  (default `x`).
- **Value** — the replacement for substitute, for example `2`.
- **Result** — the derived value or an error.

## Operations

| Operation     | Needs            | Example input      | Result       |
| ------------- | ---------------- | ------------------ | ------------ |
| Evaluate      | expression       | `2+3`              | `5.0`        |
| Simplify      | expression       | `(x^2-1)/(x-1)`    | `x+1`        |
| Expand        | expression       | `(x+1)^2`          | `x^2+2*x+1`  |
| Factor        | expression       | `x^2+2*x+1`        | `(x+1)^2`    |
| Differentiate | variable         | `x^2+2*x+1`        | `2*x+2`      |
| Integrate     | variable         | `x^2`              | `x^3/3`      |
| Solve         | variable         | `x^2=4`            | `list[-2,2]` |
| Substitute    | variable + value | `x^2+2*x+1`, `x=2` | `9`          |

Use the **Copy** button to copy the result to the system clipboard, and **Close**
to dismiss the dialog.

## Errors and limits

- Input that cannot be parsed shows "Could not evaluate the expression."
- A very large expression shows "Expression is too large."
- Exceptions such as `1/0` are displayed as Giac reports them (for example
  `infinity`), not as an ordinary finite answer.
- A computation that exceeds the time bound shows "Timed out."
- The engine runs in-process and offline; nothing is sent over the network.

## Limitations

- **Preview only.** The result is not inserted into the note and no ink, undo
  history, metadata, or saved file is changed.
- No handwriting recognition: the expression is typed.
- Results follow Giac's exact/numeric semantics; results are deterministic for the
  pinned engine (Giac 2.0.0-19), but a future engine change can change them.
- The CAS is currently packaged for the Linux desktop build only. Other targets
  report the operation as unavailable until their engine packaging is added.
- The self-test (`make -C syncscribble cas_selftest`) covers the operations and
  error cases with synthetic expressions; it does not replace on-screen testing.
