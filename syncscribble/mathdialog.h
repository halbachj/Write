#pragma once

#include "ugui/widgets.h"
#include "casengine.h"

#include <functional>

class TextEdit;

// Modal, preview-only typed-expression calculator. It never modifies the note.
class MathDialog : public Dialog {
public:
  MathDialog();

  void runOperation();
  void copyResult();

private:
  CasEngine engine;
  TextEdit* expressionEdit = NULL;
  TextEdit* variableEdit = NULL;
  TextEdit* valueEdit = NULL;
  TextEdit* resultEdit = NULL;
  ComboBox* operationCombo = NULL;
  bool computing = false;
};

// Small dialog for entering/editing one CAS section cell. Evaluates the raw
// expression on OK and hands it to the caller for insertion.
class CasCellDialog : public Dialog {
public:
  CasCellDialog(std::function<void(const std::string&, const CasResult&)> onSubmit,
                const std::string& initial = std::string(),
                std::function<void()> onDelete = std::function<void()>());

  void submit();

private:
  CasEngine engine;
  TextEdit* expressionEdit = NULL;
  TextEdit* statusEdit = NULL;
  std::function<void(const std::string&, const CasResult&)> onSubmit;
  std::function<void()> onDelete;
};