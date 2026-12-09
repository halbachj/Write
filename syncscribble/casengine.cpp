#include "casengine.h"

#include <chrono>
#include <condition_variable>
#include <cctype>
#include <memory>
#include <mutex>
#include <thread>

// Giac's stable C entry point. It returns a pointer to a global buffer, so the
// result must be copied before the next call. Giac is only linked on desktop
// Linux for now; other targets report the operation as unsupported.
#if defined(__linux__) && !defined(__ANDROID__)
extern "C" const char* caseval(const char* command);
#endif

namespace {

const std::size_t kMaxExpressionLength = 1024;
const std::size_t kMaxValueLength = 256;

struct Job {
  std::mutex mutex;
  std::condition_variable condition;
  bool done = false;
  CasResult result;
};

#if defined(__linux__) && !defined(__ANDROID__)
std::mutex gGiacMutex;
#endif

// cells use csolve (real + complex) for solving; map lowercase solve(...) to it
std::string normalizeCellCommand(const std::string& input) {
  std::string output;
  output.reserve(input.size() + 1);
  for (std::size_t i = 0; i < input.size();) {
    if (input.compare(i, 6, "solve(") == 0 &&
        (i == 0 || !(std::isalnum(static_cast<unsigned char>(input[i - 1])) || input[i - 1] == '_'))) {
      output += "csolve(";
      i += 6;
    } else {
      output += input[i++];
    }
  }
  return output;
}

CasResult fail(const std::string& expression, const char* error) {
  CasResult result;
  result.ok = false;
  result.expression = expression;
  result.error = error;
  return result;
}

std::string trim(const std::string& text) {
  std::size_t begin = 0;
  while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin])))
    ++begin;
  std::size_t end = text.size();
  while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])))
    --end;
  return text.substr(begin, end - begin);
}

bool isIdentifier(const std::string& text) {
  if (text.empty())
    return false;
  unsigned char first = static_cast<unsigned char>(text[0]);
  if (!(std::isalpha(first) || first == '_'))
    return false;
  for (std::size_t i = 1; i < text.size(); ++i) {
    unsigned char c = static_cast<unsigned char>(text[i]);
    if (!(std::isalnum(c) || c == '_'))
      return false;
  }
  return true;
}

bool needsVariable(CasOp op) {
  return op == CasOp::Differentiate || op == CasOp::Integrate ||
         op == CasOp::Solve || op == CasOp::Substitute;
}

// Builds the Giac command for an operation. Returns false with an error kind.
bool buildCommand(const std::string& expression,
                  CasOp op,
                  const std::string& variable,
                  const std::string& value,
                  std::string& command,
                  const char*& error) {
  std::string var = trim(variable);
  if (needsVariable(op)) {
    if (var.empty()) {
      error = "unsupported";
      return false;
    }
    if (!isIdentifier(var)) {
      error = "parse";
      return false;
    }
  }

  switch (op) {
  case CasOp::Evaluate:
    command = "evalf(" + expression + ")";
    break;
  case CasOp::Simplify:
    command = "simplify(" + expression + ")";
    break;
  case CasOp::Expand:
    command = "expand(" + expression + ")";
    break;
  case CasOp::Factor:
    command = "factor(" + expression + ")";
    break;
  case CasOp::Differentiate:
    command = "diff(" + expression + ", " + var + ")";
    break;
  case CasOp::Integrate:
    command = "integrate(" + expression + ", " + var + ")";
    break;
  case CasOp::Solve:
    command = "solve(" + expression + ", " + var + ")";
    break;
  case CasOp::Substitute: {
    std::string replacement = trim(value);
    if (replacement.empty() || replacement.size() > kMaxValueLength) {
      error = replacement.empty() ? "unsupported" : "too-large";
      return false;
    }
    command = "subst(" + expression + ", " + var + "=" + replacement + ")";
    break;
  }
  default:
    error = "unsupported";
    return false;
  }
  return true;
}

CasResult evalCommand(const std::string& command, const std::string& expression) {
#if defined(__linux__) && !defined(__ANDROID__)
  std::string raw;
  {
    std::lock_guard<std::mutex> lock(gGiacMutex);
    const char* result = caseval(command.c_str());
    if (result)
      raw = result;
  }
  if (raw.empty() || raw == "undef")
    return fail(expression, "parse");
  CasResult result;
  result.ok = true;
  result.expression = expression;
  result.value = raw;
  return result;
#else
  // Desktop Linux is the only target linking Giac so far.
  (void)command;
  return fail(expression, "unsupported");
#endif
}

} // namespace

const char* casOpName(CasOp op) {
  switch (op) {
  case CasOp::Evaluate: return "evaluate";
  case CasOp::Simplify: return "simplify";
  case CasOp::Expand: return "expand";
  case CasOp::Factor: return "factor";
  case CasOp::Differentiate: return "differentiate";
  case CasOp::Integrate: return "integrate";
  case CasOp::Solve: return "solve";
  case CasOp::Substitute: return "substitute";
  }
  return "unknown";
}

CasResult CasEngine::run(const std::string& expression,
                         CasOp op,
                         const std::string& variable,
                         const std::string& value,
                         int timeoutMs) const {
  std::string trimmed = trim(expression);
  if (trimmed.empty())
    return fail(trimmed, "parse");
  if (trimmed.size() > kMaxExpressionLength)
    return fail(trimmed, "too-large");

  std::string command;
  const char* buildError = nullptr;
  if (!buildCommand(trimmed, op, variable, value, command, buildError))
    return fail(trimmed, buildError);
  return runBounded(command, trimmed, timeoutMs);
}

CasResult CasEngine::runCommand(const std::string& expression, int timeoutMs) const {
  std::string trimmed = trim(expression);
  if (trimmed.empty())
    return fail(trimmed, "parse");
  if (trimmed.size() > kMaxExpressionLength)
    return fail(trimmed, "too-large");
  return runBounded(normalizeCellCommand(trimmed), trimmed, timeoutMs);
}

void CasEngine::reset() const {
#if defined(__linux__) && !defined(__ANDROID__)
  std::lock_guard<std::mutex> lock(gGiacMutex);
  caseval("restart");
#endif
}

CasResult CasEngine::runBounded(const std::string& command,
                                const std::string& expression,
                                int timeoutMs) const {
  std::shared_ptr<Job> job = std::make_shared<Job>();
  std::thread worker([job, command, expression]() {
    CasResult result = evalCommand(command, expression);
    {
      std::lock_guard<std::mutex> lock(job->mutex);
      job->result = result;
      job->done = true;
    }
    job->condition.notify_all();
  });
  worker.detach();

  int waitMs = timeoutMs <= 0 ? 2000 : timeoutMs;
  std::unique_lock<std::mutex> lock(job->mutex);
  bool finished = job->condition.wait_for(
      lock, std::chrono::milliseconds(waitMs), [&job]() { return job->done; });
  if (!finished)
    return fail(expression, "timeout");
  return job->result;
}