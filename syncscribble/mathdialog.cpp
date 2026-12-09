#include "mathdialog.h"

#include "ugui/textedit.h"
#include "mainwindow.h"
#include "scribbleapp.h"
#include "basics.h"

#include <SDL.h>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace {

struct CasState {
  std::mutex lock;
  bool done = false;
  CasResult result;
};

const std::vector<std::string>& operationNames() {
  static std::vector<std::string> names = {
    "Evaluate", "Simplify", "Expand", "Factor",
    "Differentiate", "Integrate", "Solve", "Substitute"};
  return names;
}

} // namespace

MathDialog::MathDialog() : Dialog(createDialogNode()) {
  Rect pbbox = ScribbleApp::win->winBounds();
  setWinBounds(Rect::centerwh(
      pbbox.center(),
      std::min(pbbox.width(), Dim(620)),
      std::min(pbbox.height() - Dim(60), Dim(460))));

  expressionEdit = createTextEdit();
  expressionEdit->node->setAttribute("box-anchor", "hfill");
  expressionEdit->setEmptyText("e.g. x^2+2*x+1");

  operationCombo = createComboBox(operationNames());

  variableEdit = createTextEdit();
  variableEdit->setEmptyText("x");

  valueEdit = createTextEdit();
  valueEdit->setEmptyText("2");

  resultEdit = createTextEdit();
  resultEdit->editMode = TextEdit::READ_ONLY;
  resultEdit->node->setAttribute("box-anchor", "hfill");
  resultEdit->setText("");

  Widget* dialogBody = selectFirst(".body-container");
  dialogBody->setMargins(0, 8);
  dialogBody->addWidget(createTitledRow(_("Expression:"), expressionEdit));
  dialogBody->addWidget(createTitledRow(_("Operation:"), operationCombo));
  dialogBody->addWidget(createTitledRow(_("Variable:"), variableEdit));
  dialogBody->addWidget(createTitledRow(_("Value:"), valueEdit));
  dialogBody->addWidget(createTitledRow(_("Result:"), resultEdit));

  setTitle(_("Math Calculator"));

  acceptBtn = addButton(_("Run"), [this]() { runOperation(); });
  addButton(_("Copy"), [this]() { copyResult(); });
  cancelBtn = addButton(_("Close"), [this]() { finish(CANCELLED); });
}

void MathDialog::runOperation() {
  if (computing)
    return;

  std::string expression = expressionEdit->text();
  if (expression.empty()) {
    resultEdit->setText(_("Enter an expression."));
    return;
  }

  int index = operationCombo ? operationCombo->index() : 0;
  CasOp op = static_cast<CasOp>(index >= 0 && index <= 7 ? index : 0);
  std::string variable = variableEdit->text();
  std::string value = valueEdit->text();

  bool needsVariable = op == CasOp::Differentiate || op == CasOp::Integrate ||
                       op == CasOp::Solve || op == CasOp::Substitute;
  if (needsVariable && variable.empty()) {
    resultEdit->setText(_("Enter a variable for this operation."));
    return;
  }
  if (op == CasOp::Substitute && value.empty()) {
    resultEdit->setText(_("Enter a value to substitute."));
    return;
  }

  computing = true;
  resultEdit->setText(_("Computing..."));

  std::shared_ptr<CasState> state = std::make_shared<CasState>();
  CasEngine engineCopy = engine;
  std::thread([state, engineCopy, expression, op, variable, value]() {
    CasResult casResult = engineCopy.run(expression, op, variable, value, 2000);
    std::lock_guard<std::mutex> guard(state->lock);
    state->result = casResult;
    state->done = true;
  }).detach();

  gui()->setTimer(30, this, [this, state]() {
    if (!state->done)
      return 30;
    CasResult casResult;
    {
      std::lock_guard<std::mutex> guard(state->lock);
      casResult = state->result;
    }
    if (casResult.ok) {
      resultEdit->setText(casResult.value.c_str());
    } else if (casResult.error == "timeout") {
      resultEdit->setText(_("Timed out. Try a simpler expression."));
    } else if (casResult.error == "too-large") {
      resultEdit->setText(_("Expression is too large."));
    } else if (casResult.error == "unsupported") {
      resultEdit->setText(_("This operation is unavailable for this input."));
    } else {
      resultEdit->setText(_("Could not evaluate the expression."));
    }
    computing = false;
    return 0;
  });
}

void MathDialog::copyResult() {
  std::string text = resultEdit->text();
  if (!text.empty())
    SDL_SetClipboardText(text.c_str());
}

CasCellDialog::CasCellDialog(std::function<void(const std::string&, const CasResult&)> _onSubmit,
                             const std::string& initial,
                             std::function<void()> _onDelete)
  : Dialog(createDialogNode()), onSubmit(_onSubmit), onDelete(_onDelete) {
  Rect pbbox = ScribbleApp::win->winBounds();
  setWinBounds(Rect::centerwh(
      pbbox.center(),
      std::min(pbbox.width(), Dim(520)),
      std::min(pbbox.height() - Dim(60), Dim(320))));

  expressionEdit = createTextEdit();
  expressionEdit->node->setAttribute("box-anchor", "hfill");
  expressionEdit->setEmptyText("e.g. a=2 or Factor(x^2-1)");
  if (!initial.empty())
    expressionEdit->setText(initial.c_str());

  statusEdit = createTextEdit();
  statusEdit->editMode = TextEdit::READ_ONLY;
  statusEdit->node->setAttribute("box-anchor", "hfill");
  statusEdit->setText("");

  Widget* dialogBody = selectFirst(".body-container");
  dialogBody->setMargins(0, 8);
  dialogBody->addWidget(createTitledRow(_("Expression:"), expressionEdit));
  dialogBody->addWidget(createTitledRow(_("Result:"), statusEdit));

  setTitle(_("CAS cell"));
  acceptBtn = addButton(_("Insert"), [this]() { submit(); });
  if(onDelete)
    addButton(_("Delete cell"), [this]() {
      std::function<void()> remove = onDelete;
      finish(CANCELLED);
      remove();
    });
  cancelBtn = addButton(_("Close"), [this]() { finish(CANCELLED); });
}

void CasCellDialog::submit() {
  std::string expression = expressionEdit->text();
  if (expression.empty()) {
    statusEdit->setText(_("Enter an expression."));
    return;
  }
  CasResult casResult = engine.runCommand(expression, 2000);
  if (!casResult.ok) {
    statusEdit->setText((std::string(_("Could not evaluate: ")) + casResult.error).c_str());
    return;
  }
  statusEdit->setText(casResult.value.c_str());
  if (onSubmit)
    onSubmit(expression, casResult);
  expressionEdit->setText("");
}