#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0

"""Run local agent experiments against an ESP32-P4 example."""

from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import run_eval
from config import AUTOSEARCH_DIR, Config


def log(message: str) -> None:
    print(f"[loop] {message}", flush=True)


def now() -> str:
    return dt.datetime.now(dt.timezone.utc).isoformat()


class Loop:
    def __init__(self, cfg: Config, branch: str | None = None):
        self.cfg = cfg
        self.branch = branch or cfg.branch
        self.repo = cfg.repo_dir
        self.app_rel = cfg.repo_relative(cfg.app_dir)
        self.description_text = ""
        self.cfg.prepare_state()

    def git(self, *args: str, check: bool = True) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            ["git", "-C", str(self.repo), *args],
            capture_output=True,
            text=True,
            check=check,
        )

    def ensure_branch(self) -> None:
        if not self.branch:
            raise SystemExit("[loop] --branch or [run].branch is required")
        current = self.git("branch", "--show-current").stdout.strip()
        if current == self.branch:
            return
        exists = self.git("show-ref", "--verify", "--quiet",
                          f"refs/heads/{self.branch}", check=False)
        if exists.returncode == 0:
            self.git("switch", self.branch)
        else:
            self.git("switch", "-c", self.branch)
        log(f"working on local branch {self.branch}")

    def preflight(self) -> None:
        agent_command = {
            "cursor": "cursor-agent",
            "claude": "claude",
            "opencode": "opencode",
        }.get(self.cfg.adapter)
        if agent_command is None:
            raise SystemExit(f"[loop] unsupported agent adapter: "
                             f"{self.cfg.adapter}")
        for tool in ("git", "idf.py", agent_command):
            if shutil.which(tool) is None:
                raise SystemExit(f"[loop] {tool} is not on PATH")
        status = self.git("status", "--porcelain").stdout.splitlines()
        tracked_changes = [
            line for line in status
            if not line.startswith("?? ")
            and not line.endswith("examples/autosearch-p4/task_additions.md")
        ]
        if tracked_changes:
            raise SystemExit("[loop] commit tracked changes before starting:\n"
                             + "\n".join(tracked_changes))
        if not (self.cfg.app_dir / "main").exists():
            raise SystemExit(f"[loop] application directory is incomplete: "
                             f"{self.cfg.app_dir}")

    def untracked(self) -> set[str]:
        result = self.git("ls-files", "--others", "--exclude-standard",
                          "--", self.app_rel)
        return set(result.stdout.splitlines())

    def reset_app(self, head: str, before_untracked: set[str]) -> None:
        self.git("restore", "--source", head, "--staged", "--worktree",
                 "--", self.app_rel)
        for path in self.untracked() - before_untracked:
            (self.repo / path).unlink(missing_ok=True)
        shutil.rmtree(self.cfg.app_dir / "tmp" / "handoff", ignore_errors=True)

    def prompt(self, evaluation: str) -> str:
        additions = self.cfg.app_dir / "task_additions.md"
        extra = additions.read_text() if additions.exists() else ""
        functions = "\n".join(f"- {line}" for line in self.cfg.target_lines())
        values = (
            f"Repository root: {self.repo}\n"
            f"Application example: {self.cfg.app_dir}\n"
            f"Editable area: {', '.join(self.cfg.editable_repo_paths())}\n"
            f"Functions to optimize:\n{functions}\n"
            f"New-file suffix: {self.cfg.suffix}\n"
            f"Instruction docs: {self.cfg.docs_dir}\n"
            f"Handoff directory: {self.cfg.app_dir / 'tmp' / 'handoff'}\n"
            f"Evaluation command: {evaluation}\n"
        )
        program = (AUTOSEARCH_DIR / "program.md").read_text()
        return program + "\n\n## Experiment parameters\n\n" + values + \
            "\n## Example-specific additions\n\n" + extra

    def run_agent(self, exp: int) -> tuple[int, Path]:
        handoff_dir = self.cfg.app_dir / "tmp" / "handoff"
        shutil.rmtree(handoff_dir, ignore_errors=True)
        log_path = self.cfg.logs_dir / f"exp-{exp:03d}.jsonl"
        evaluation = f"python3 {AUTOSEARCH_DIR / 'run_eval.py'} " \
                     f"--config {self.cfg.config_path}"
        prompt = self.prompt(evaluation)
        if self.cfg.adapter == "cursor":
            command = [
                "cursor-agent", "-p", "--force", "--trust",
                "--output-format", "stream-json",
                "--workspace", str(self.repo),
            ]
            if self.cfg.model:
                command[1:1] = ["--model", self.cfg.model]
            command.append(prompt)
        elif self.cfg.adapter == "claude":
            command = [
                "claude", "--permission-mode", "auto",
                "--output-format", "stream-json", "--verbose", "-p", prompt,
            ]
            if self.cfg.model:
                command[1:1] = ["--model", self.cfg.model]
        else:
            command = ["opencode", "run", "--format", "json", "--auto",
                       "--dir", str(self.repo)]
            if self.cfg.model:
                command += ["-m", self.cfg.model]
            command.append(prompt)
        log(f"starting cursor-agent for experiment {exp}")
        with log_path.open("w") as output:
            process = subprocess.Popen(
                command,
                cwd=self.repo,
                env={**os.environ, "PWD": str(self.repo)},
                stdin=subprocess.DEVNULL,
                stdout=output,
                stderr=subprocess.STDOUT,
                text=True,
            )
            return_code = process.wait()
        return return_code, log_path

    def make_patch(self, head: str, before_untracked: set[str], exp: int) -> tuple[Path | None, list[str]]:
        handoff = self.cfg.app_dir / "tmp" / "handoff"
        description = handoff / "description.md"
        if not description.exists():
            log("agent did not produce description.md")
            return None, []
        self.description_text = description.read_text()
        patch = self.cfg.patches_dir / f"exp-{exp:03d}.patch"
        patch_parts = self.git("diff", "--binary", head, "--", self.app_rel).stdout
        handoff_prefix = f"{self.app_rel}/tmp/handoff/"
        new_files = sorted(
            path for path in self.untracked() - before_untracked
            if not path.startswith(handoff_prefix)
        )
        for path in new_files:
            diff = subprocess.run(
                ["git", "diff", "--no-index", "--binary", "/dev/null", path],
                cwd=self.repo, capture_output=True, text=True,
            )
            patch_parts += diff.stdout
        patch.write_text(patch_parts)
        if not patch_parts.strip():
            log("agent produced no changes")
            return None, []
        changed = self.git("diff", "--name-only", head, "--",
                           self.app_rel).stdout.splitlines() + new_files
        changed = list(dict.fromkeys(changed))
        bad = [path for path in changed if not self.cfg.is_allowed(path)]
        if bad:
            log("rejecting patch outside allowed paths: " + ", ".join(bad))
            return None, []
        return patch, changed

    def description(self, exp: int) -> str:
        if not self.description_text:
            return f"experiment {exp}"
        return self.description_text.splitlines()[0].strip()[:160] or \
            f"experiment {exp}"

    def best_score(self) -> float:
        subjects = self.git("log", "--format=%s").stdout.splitlines()
        scores = []
        for subject in subjects:
            match = re.search(r"\(score ([0-9.]+)\)$", subject)
            if match:
                scores.append(float(match.group(1)))
        return max(scores, default=1.0)

    def restore_and_apply(self, head: str, before_untracked: set[str],
                          patch: Path) -> list[str]:
        self.reset_app(head, before_untracked)
        result = self.git("apply", str(patch), check=False)
        if result.returncode:
            log(f"patch does not apply: {result.stderr.strip()}")
            return []
        return self.git("diff", "--name-only", head, "--",
                        self.app_rel).stdout.splitlines() + [
                            path for path in self.untracked() - before_untracked
                        ]

    def commit_changed(self, paths: list[str], message: str) -> None:
        self.git("add", "--", *paths)
        self.git("commit", "-m", message)

    def record(self, data: dict) -> None:
        with self.cfg.ledger_path.open("a") as ledger:
            ledger.write(json.dumps(data) + "\n")

    def run(self, iterations: int) -> None:
        self.preflight()
        self.ensure_branch()
        if not self.cfg.baseline_path.exists():
            log("recording ANSI baseline")
            baseline = run_eval.run(self.cfg, write_baseline=True)
            if baseline["status"] != "ok":
                raise SystemExit(f"[loop] baseline failed: {baseline}")

        best = self.best_score()
        for exp in range(1, iterations + 1):
            head = self.git("rev-parse", "HEAD").stdout.strip()
            before_untracked = self.untracked()
            started = now()
            status, transcript = self.run_agent(exp)
            patch, _ = self.make_patch(head, before_untracked, exp)
            if patch is None:
                self.reset_app(head, before_untracked)
                self.record({"experiment": exp, "started": started,
                             "status": "no_patch", "kept": False,
                             "transcript": transcript.name})
                continue

            changed = self.restore_and_apply(head, before_untracked, patch)
            result = run_eval.run(self.cfg)
            score = result.get("score")
            threshold = best * (1.0 + self.cfg.percent / 100.0)
            kept = result["status"] == "ok" and score is not None and \
                score >= threshold
            data = {
                "experiment": exp, "started": started, "finished": now(),
                "status": result["status"], "score": score, "best": best,
                "kept": kept, "result": result, "transcript": transcript.name,
            }
            if kept:
                message = f"exp: {self.description(exp)} (score {score:.4f})"
                self.commit_changed(changed, message)
                best = score
                log(f"kept experiment {exp}: score {score:.4f}")
            else:
                self.reset_app(head, before_untracked)
                log(f"reverted experiment {exp}: {result}")
            self.record(data)
        log(f"completed {iterations} iterations")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", default="autoresearch.toml")
    parser.add_argument("--branch")
    parser.add_argument("-n", "--iterations", type=int)
    args = parser.parse_args()
    cfg = Config(args.config)
    Loop(cfg, args.branch).run(args.iterations or cfg.iterations)


if __name__ == "__main__":
    main()
