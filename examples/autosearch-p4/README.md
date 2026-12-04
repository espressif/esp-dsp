# Autosearch P4 Example

This example shows how to use [`esp-dsp/autosearch`](../../autosearch/README.md), a method for automatically optimizing and writing processor-specific functions with AI for ESP32 devices. Unity starts the application. The application provides tests that check whether the function works and a test that measures how fast it runs.

> **Warning:** Running the AI agent in this example consumes a large number of tokens and may incur significant monetary costs. You run it at your own risk. We recommend trying it with free models first.

## What the example does

The function is `dsps_memcopy_ansi` in `modules/memcopy`. The correctness tests check the copy, including alignment and canaries. The performance test prints `CASE dsps_memcopy_ansi pass cycles=...` for a fixed length. The application prints `Start autosearch-p4` and then calls `unity_run_menu()`, which runs those tests.

The runner reads `../../autosearch/program.md` and the values in `autoresearch.toml`. The agent adds a new implementation next to the original. The new file name uses the suffix in `[naming]`. The original function and its tests stay in place. The new tests are a copy of the existing tests with the function name changed.

Instruction notes for the ESP32-P4 memory operations are in the directory named by `paths.docs`. In this example that directory is `docs/`.

## Run and check

Export ESP-IDF, then work in this directory. Set the board serial port in `autoresearch.toml` under `[board]`. The same port is `PORT` in the commands below.

Build and flash the application, then open the serial monitor:

```sh
idf.py set-target esp32p4
idf.py -p PORT build flash monitor
```

`idf.py set-target esp32p4` is needed once, before the first build. After the line `Press ENTER to see the list of tests.`, type `*` and press Enter. Unity runs every test in the application.

A successful run prints `BENCH_START`, then `CASE dsps_memcopy_ansi pass cycles=...`, then `BENCH_DONE`, and a Unity summary with `0 Failures`. Exit the monitor with Ctrl-].

The same check can be run by the evaluation script. It builds the application, flashes `PORT` from `autoresearch.toml`, sends `*` after the Unity menu, and prints the result:

```sh
python3 ../../autosearch/run_eval.py --config autoresearch.toml --write-baseline
```

`status=ok` means the build, flash, and tests succeeded. `--write-baseline` stores the measured cycle count of the current implementation. The script reports `score=1.0` when it has only that measurement.

To run the optimizer, `cursor-agent`, `claude`, or `opencode` must be on `PATH`, matching `[agent]` in `autoresearch.toml`. The loop creates a local branch, asks the agent for one change per iteration, evaluates that change on the board, and commits a change only when the new implementation is faster by the configured step:

```sh
python3 ../../autosearch/run_loop.py \
    --config autoresearch.toml \
    --branch example_autosearch_run
```

`-n` sets the iteration count. Without `-n`, the loop uses `iterations` from `autoresearch.toml`. The branch is not pushed. To drop that local branch and the files created by a run, from the repository root:

```sh
sh autosearch/clean.sh
```

## Layout

`main/` starts Unity. `modules/memcopy/void/` contains the implementation, `modules/memcopy/include/` contains the declaration, and `modules/memcopy/test/` contains the Unity tests. `autoresearch.toml` is the example configuration. The runner scripts are in `../../autosearch/`.

## Configuration

`autoresearch.toml` selects the serial port, the IDF target, the directories the agent may edit, the functions to optimize, the suffix for new files, the agent, and the iteration count. Each field has a comment in that file. Paths in the file are relative to this directory. The git root is the esp-dsp repository that contains this example.
