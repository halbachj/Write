#pragma once

#include <string>

enum class CasOp {
  Evaluate,
  Simplify,
  Expand,
  Factor,
  Differentiate,
  Integrate,
  Solve,
  Substitute,
};

struct CasResult {
  bool ok = false;
  std::string expression;  // echoed/normalized input, for future persistence
  std::string value;       // derived result; never persisted
  std::string error;       // parse|unsupported|domain|too-large|timeout|engine
};

const char* casOpName(CasOp op);

// Offline typed-expression adapter over the embedded Giac library.
// All Giac calls are serialized; run() may be called from any thread.
class CasEngine {
public:
  // A bounded wait: on timeout the result is discarded and "timeout" returned.
  CasResult run(const std::string& expression,
                CasOp op,
                const std::string& variable = std::string(),
                const std::string& value = std::string(),
                int timeoutMs = 2000) const;

  // Evaluates a raw Giac command/expression (used by CAS section cells).
  CasResult runCommand(const std::string& expression, int timeoutMs = 2000) const;

  // Clears the engine's variables/functions (for per-section scoping).
  void reset() const;

private:
  CasResult runBounded(const std::string& command,
                       const std::string& expression,
                       int timeoutMs) const;
};