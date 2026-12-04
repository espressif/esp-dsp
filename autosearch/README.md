# esp-dsp autosearch

`autosearch` is a method for automatically optimizing and writing processor-specific functions with AI for ESP32 devices. It runs an optimization loop for an ESP-IDF example that uses Unity to start the application and provide tests for verifying and measuring function implementations on a connected board. The loop builds the example, flashes it, runs the tests, and reads the cycle counts. An AI agent adds a new implementation beside the original one. The loop keeps that implementation when the tests pass and the new code is faster than the current best by the configured step. A kept change is committed on a local branch. The branch is not pushed. A rejected change is removed from the example directory. The rest of the repository is left as it is.

A run has a local branch, an instruction directory, an optimization target, a stop rule, and an agent.

> **Warning:** Running the AI agent in this optimization loop consumes a large number of tokens and may incur significant monetary costs. You run it at your own risk. We recommend trying it with free models first.

# Configuration file (`autoresearch.toml`)

## Run branch

The branch is where the scripts record the optimization. They create it from the current HEAD and do not push it. The name is `--branch` on the command line, or `branch` in `[run]` of the example `autoresearch.toml`. Each agent uses its own branch. A second agent uses a name with that agent appended.

## Instruction directory

The instruction directory holds the processor notes the agent reads before writing target-specific code. Its path is `docs` in `[paths]`, relative to the example `autoresearch.toml`. In the ESP32-P4 example it is `examples/autosearch-p4/docs`. The notes there are the memory load instructions in `01_Read_Instructions.md` and the memory store instructions in `02_Write_Instructions.md`.

## Optimization target

The optimization target is in the example `autoresearch.toml`. Paths in that file are relative to the directory that contains it. `git.repo` is the git root, the directory that contains `.git`. `paths.editable` is the directory where the agent may create and change files. Each filled `[[optimize]]` entry has the existing function name and the source file to improve. Every filled entry is passed to the agent. An entry with an empty function and an empty file is omitted. The source file is a separate field from `paths.editable`. `[naming]` has `suffix`, which is added to the new file. The field is required. The agent chooses a `.c` or `.S` file. The original source, its tests, and its old declaration stay unchanged. The new declaration is added to the existing header. The new tests are a copy of the existing tests with the function name changed. `test` and `include` are next to the directory that contains the source file.

## Iterations and acceptance threshold

`iterations` and `percent` are in the same file. `iterations` is the number of experiments. When it is set, the loop stops after that many iterations. `percent` is the minimum coefficient gain from one kept step to the next. It is not the total gain from the first measurement. A step is kept only when it reaches that gain.

## Test format

### Correctness test

A correctness test is an ordinary Unity test. It checks the function result and prints no benchmark lines. Any Unity failure discards the iteration.

### Performance test

A performance test is a separate Unity test. It measures the function and prints one block that `run_eval.py` reads:

```
BENCH_START cases=<N>
CASE <name> <pass|fail> <field>=<value> ...
BENCH_DONE cases=<N> fails=<F>
```

`BENCH_START` opens the block. `cases` is the number of `CASE` lines in it and is required. `BENCH_DONE` closes the block. `cases` and `fails` are required. `fails` is the number of failed cases in the block. A non-zero `fails` discards the iteration.

### Case fields

`CASE` is one measured function. `name` is the function name and is required. `pass` or `fail` is required. `fail` discards the iteration. `cycles` is the cycle count of that function and is required. The test does not print `old`, `new`, or `ratio`.

### Baseline

Before a new function exists, the original performance test prints `CASE <function> pass cycles=<count>`. The script stores that count for each function named in `[[optimize]]`. The score of this run is 1.

### Comparison

The new performance test is a copy of the original test with the function name changed. It prints `CASE <function><suffix> pass cycles=<count>`. The script divides the stored count of `<function>` by the cycle count of `<function><suffix>`. That quotient is the coefficient. A larger coefficient means the new function is faster. The original test still prints its own `cycles` on later runs. The script does not use those later counts. The score uses the stored baseline.

`min`, `med`, `old`, `new`, `ratio`, and `reason` may appear on a `CASE` line. The script does not use them for the score.

## Handoff and git

The agent writes `description.md` in `<example>/tmp/handoff/` before it finishes. The runner passes that directory as an absolute path. The first line is the commit subject. The rest of the file describes the experiment. If the file is missing, the iteration is discarded and the example directory is restored.

The runner does not read a patch from the handoff directory. It builds the patch from `git diff` of the example directory and from new untracked files there. Files under `tmp/handoff/` are left out of that patch.

Logs, the baseline, the ledger, and saved patches are stored in `<example>/work/`.

The runner then restores the example to `HEAD` and applies that patch. It builds, flashes, and runs the tests. A step is kept when the tests pass and the score reaches the configured percent gain. The kept files are committed on the run branch. The commit subject is `exp: `, the first line of `description.md`, and `(score X.XXXX)`. A step that fails or is below the gain is not committed, and the example directory is restored again. The branch is not pushed. The rest of the repository is not restored or cleaned.

## Agent

The agent name and model are optional. `[agent]` `adapter` defaults to `cursor`. `model` may be empty, and then the adapter default is used. The matching command, `cursor-agent`, `claude`, or `opencode`, must be on `PATH`.

## Example

The example that shows this loop is [`examples/autosearch-p4`](../examples/autosearch-p4/README.md). It is a standalone application with its own `CMakeLists.txt`. `autoresearch.toml` in the example holds the values above. `modules/memcopy/void` holds the original function, `modules/memcopy/test` holds its correctness and performance tests, and `modules/memcopy/include` holds its declaration. `main` starts Unity. `docs` is the instruction directory. `task_additions.md` is an optional addition to the common task text in `program.md`. `autoresearch.toml` in this directory is the template for an example configuration. Files required to build and run the project, including `CMakeLists.txt`, may be changed so the new source and tests are built. The scripts reset and clean only inside the example directory.

### Scripts

`run_eval.py` builds, flashes, and scores one application. `run_loop.py` repeats that evaluation for the configured number of iterations. `clean.sh` deletes the local run branch and the files created by a run.

### Run

Run from the example directory after exporting ESP-IDF:

```sh
python3 ../../autosearch/run_eval.py --config autoresearch.toml --write-baseline
python3 ../../autosearch/run_loop.py \
    --config autoresearch.toml \
    --branch example_autosearch_run \
    -n 5
```
