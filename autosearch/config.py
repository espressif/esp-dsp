# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0

"""Configuration for the esp-dsp autosearch runner."""

from __future__ import annotations

import os
import tomllib
from pathlib import Path


AUTOSEARCH_DIR = Path(__file__).resolve().parent


class Config:
    def __init__(self, config_path: str | os.PathLike[str]):
        self.config_path = Path(config_path).resolve()
        self.config_dir = self.config_path.parent
        data = tomllib.loads(self.config_path.read_text())

        project = data.get("project", {})
        self.name = project.get("name", self.config_dir.name)
        repo_value = project.get("repo", data.get("git", {}).get("repo", "../.."))
        self.repo_dir = self._resolve(repo_value)
        self.app_dir = self._resolve(project.get("app", "."))

        run = data.get("run", {})
        self.iterations = int(run.get("iterations", 10))
        self.percent = float(run.get("percent", 0.0))
        self.branch = run.get("branch", "")

        board = data.get("board", {})
        self.port = board.get("port", "")
        self.target = data.get("build", {}).get("target", "esp32p4")

        paths = data.get("paths", {})
        self.editable = list(paths.get("editable", []))
        self.exclude = list(paths.get("exclude", []))
        self.docs_dir = self._resolve(str(paths.get("docs", "docs")))

        naming = data.get("naming", {})
        self.suffix = str(naming.get("suffix", data.get("suffix", "")))
        optimize = data.get("optimize", [])
        if isinstance(optimize, dict):
            if not self.suffix:
                self.suffix = str(optimize.get("suffix", ""))
            optimize = [optimize]
        self.targets = [
            {
                "function": str(item.get("function", "")),
                "file": str(item.get("file", "")),
            }
            for item in optimize
            if str(item.get("function", "")).strip()
            or str(item.get("file", "")).strip()
        ]
        self.function = self.targets[0]["function"] if self.targets else ""
        self.source_file = self.targets[0]["file"] if self.targets else ""

        agent = data.get("agent", {})
        self.adapter = agent.get("adapter", "cursor")
        self.model = agent.get("model", "")

        self.state_dir = self.app_dir / "work"
        self.baseline_path = self.state_dir / "baseline.json"
        self.ledger_path = self.state_dir / "ledger.jsonl"
        self.logs_dir = self.state_dir / "logs"
        self.patches_dir = self.state_dir / "patches"

        self._validate()

    def _resolve(self, value: str) -> Path:
        path = Path(value)
        return path if path.is_absolute() else (self.config_dir / path).resolve()

    def repo_relative(self, path: str | os.PathLike[str]) -> str:
        return os.path.relpath(Path(path).resolve(), self.repo_dir)

    def editable_repo_paths(self) -> list[str]:
        return [self.repo_relative(self.config_dir / path)
                for path in self.editable]

    def source_repo_path(self) -> str:
        return self.repo_relative(self.config_dir / self.source_file)

    def target_lines(self) -> list[str]:
        return [
            f"{target['function']}: "
            f"{self.repo_relative(self.config_dir / target['file'])}"
            for target in self.targets
        ]

    def is_allowed(self, rel_path: str) -> bool:
        """Allow the optimization area and files needed to build the example."""
        path = rel_path.rstrip("/")
        editable = self.editable_repo_paths()
        if any(path == item or path.startswith(item + "/") for item in editable):
            return not any(path == item.rstrip("/") or
                           path.startswith(item.rstrip("/") + "/")
                           for item in self.exclude)

        app = self.repo_relative(self.app_dir)
        build_files = {
            f"{app}/CMakeLists.txt",
            f"{app}/sdkconfig.defaults",
            f"{app}/sdkconfig.defaults.esp32p4",
            f"{app}/main/CMakeLists.txt",
            f"{app}/main/autosearch_main.c",
        }
        return path in build_files

    def _validate(self) -> None:
        required = {
            "repo": self.repo_dir,
            "app": self.app_dir,
        }
        for label, path in required.items():
            if not path.exists():
                raise SystemExit(f"[autosearch] {label} does not exist: {path}")
        if not (self.repo_dir / ".git").exists():
            raise SystemExit(f"[autosearch] not a git repository: {self.repo_dir}")
        if not self.editable:
            raise SystemExit("[autosearch] paths.editable must not be empty")
        if not self.docs_dir.is_dir():
            raise SystemExit(f"[autosearch] instruction directory does not exist: "
                             f"{self.docs_dir}")
        if not self.suffix:
            raise SystemExit("[autosearch] naming.suffix is required")
        if not self.targets:
            raise SystemExit("[autosearch] at least one [[optimize]] entry with "
                             "function and file is required")
        for target in self.targets:
            function = target["function"]
            source = target["file"]
            if not function or not source:
                raise SystemExit("[autosearch] each filled [[optimize]] entry "
                                 "needs function and file")
            path = self.config_dir / source
            if not path.exists():
                raise SystemExit(f"[autosearch] source file does not exist: "
                                 f"{path}")

    def prepare_state(self) -> None:
        for path in (self.state_dir, self.logs_dir, self.patches_dir):
            path.mkdir(parents=True, exist_ok=True)
