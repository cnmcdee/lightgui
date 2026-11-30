// LightGUI code generator.
//
// Turns the designed window (Project + widgets) into a compilable,
// self-contained C++/XFrame project (step 4 of the unified XFrame-native
// canvas, Nov 29 2026). The output is ALL CODE — one main.cpp that opens
// the display, creates the top-level window, sets up the SStyle_Manager,
// constructs one lg::Holder<T> per placed widget (T is the XFrame class
// for the palette type), applies the widget's properties through the
// getter/setter API, wires connected signals to stub handlers via the
// widgets' std::function callbacks, and runs an X event loop dispatching
// through lg::IWidget — plus a CMakeLists.txt, a Makefile, and a README.
// No GTK, no .ui file. Because construction is ordinary sequential code,
// a stepping debugger can walk it line by line.

#pragma once

#include <string>
#include <vector>

#include "model.h"

struct GenResult {
    bool ok = false;
    std::string error;
    std::vector<std::string> files;  // paths written, in order
};

// Writes the project into out_dir (created if needed).
GenResult generate_project(const Project& project,
                           const std::vector<Widget>& widgets,
                           const std::string& out_dir);
