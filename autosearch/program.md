# Universal optimization task

Work in the application repository and make one focused optimization
experiment. The runner provides every function to optimize, its source file,
the output suffix, the editable area, the instruction directory, and the
evaluation command separately. Empty optimization entries are omitted.

First build and run the application as it is. Do not change the existing
implementation or its existing tests. The application must continue to build
and all existing correctness tests must continue to pass.

Create a new implementation next to the existing source. Add the configured
suffix to its name. Choose C or assembly according to the target and the
optimization. Add the new declaration to the existing header; do not change
old declarations.

Create the new tests by copying the existing tests and changing only the
function name. Do not alter the behavior, inputs, correctness checks, or
benchmark cases. The existing tests must remain unchanged. Change build files
when necessary so the new implementation and tests are compiled and run.

The new performance test is a copy of the existing one and changes only the
function name. It reports only its own cycle count. The runner stores the
original function's cycle count before the new function exists, then divides
that stored count by the new test's cycle count. A larger coefficient means a
faster new implementation. Correctness has priority over performance.

Read the instruction documentation supplied with the example before writing
target-specific code. Run the full Unity application and the evaluation
command before handing off the experiment. If correctness fails, fix the
implementation or hand off no patch.

Before finishing, write `description.md` in the handoff directory given in
the experiment parameters. That directory is inside the application example.
Its first line must briefly describe the experiment. Do not commit the
experiment yourself.
