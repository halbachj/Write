#pragma once

#include "ugui/widgets.h"
#include "casengine.h"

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