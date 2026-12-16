// ===========================================================================
// student_adapter.h -- SUPPLIED. The one function you must provide.
// ===========================================================================
#ifndef DD_STUDENT_ADAPTER_H
#define DD_STUDENT_ADAPTER_H

#include <memory>

#include "dd_ui_port.h"

namespace dd::ui {

// Build an EnginePort backed by YOUR engine. Implemented in
// student_adapter.cpp, which is the only UI-side file you are expected to
// write.
std::unique_ptr<EnginePort> make_student_port();

}  // namespace dd::ui

#endif  // DD_STUDENT_ADAPTER_H
