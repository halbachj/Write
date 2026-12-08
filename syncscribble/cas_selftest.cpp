#include "casengine.h"

#include <iostream>
#include <string>

static int failures = 0;

static std::string compact(const std::string& text) {
  std::string out;
  for (char c : text) {
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      out += c;
  }
  return out;
}

static void expectValue(const char* name, CasResult result, const std::string& expected) {
  if (result.ok && compact(result.value) == compact(expected)) {
    std::cout << "PASS " << name << " -> " << result.value << "\n";
    return;
  }
  ++failures;
  std::cout << "FAIL " << name << " expected '" << expected << "' got ok=" << result.ok
            << " value='" << result.value << "' error='" << result.error << "'\n";
}

static void expectError(const char* name, CasResult result, const std::string& error) {
  if (!result.ok && result.error == error) {
    std::cout << "PASS " << name << " (error " << result.error << ")\n";
    return;
  }
  ++failures;
  std::cout << "FAIL " << name << " expected error '" << error << "' got ok=" << result.ok
            << " value='" << result.value << "' error='" << result.error << "'\n";
}

int main() {
  CasEngine engine;

  expectValue("factor", engine.run("x^2+2*x+1", CasOp::Factor), "(x+1)^2");
  expectValue("expand", engine.run("(x+1)^2", CasOp::Expand), "x^2+2*x+1");
  expectValue("simplify", engine.run("(x^2-1)/(x-1)", CasOp::Simplify), "x+1");
  expectValue("differentiate", engine.run("x^2+2*x+1", CasOp::Differentiate, "x"), "2*x+2");
  expectValue("integrate", engine.run("x^2", CasOp::Integrate, "x"), "x^3/3");
  expectValue("substitute", engine.run("x^2+2*x+1", CasOp::Substitute, "x", "2"), "9");
  expectValue("evaluate", engine.run("2+3", CasOp::Evaluate), "5.0");

  CasResult solved = engine.run("x^2=4", CasOp::Solve, "x");
  std::string solvedCompact = compact(solved.value);
  if (solved.ok && solvedCompact.find("-2") != std::string::npos &&
      solvedCompact.find("2") != std::string::npos) {
    std::cout << "PASS solve -> " << solved.value << "\n";
  } else {
    ++failures;
    std::cout << "FAIL solve got ok=" << solved.ok << " value='" << solved.value
              << "' error='" << solved.error << "'\n";
  }

  expectError("invalid", engine.run("this is not valid", CasOp::Simplify), "parse");
  expectError("too-large", engine.run(std::string(2048, '1'), CasOp::Evaluate), "too-large");
  expectError("missing-variable", engine.run("x^2", CasOp::Differentiate), "unsupported");
  expectError("bad-variable", engine.run("x^2", CasOp::Differentiate, "x; rm -rf /"), "parse");

  if (failures == 0) {
    std::cout << "ALL CAS SELF-TESTS PASSED\n";
    return 0;
  }
  std::cout << failures << " CAS SELF-TEST(S) FAILED\n";
  return 1;
}