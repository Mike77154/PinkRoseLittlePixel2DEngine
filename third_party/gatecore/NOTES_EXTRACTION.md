# Extraction note

This is a manual extraction/refactor of the gatekeeping subsystem from the TLPTL preview into a standalone C89 library.

Removed layers:

- language frontend
- DSL command vocabulary
- parser/lexer/AST/IR
- bytecode file workflow
- script examples

Kept and normalized:

- gate state
- access requirements
- pass/block result
- inventory/flags/vars
- host callback surface
- room transition pending state
- no dynamic memory model

The public surface is now plain C API, not script vocabulary.
