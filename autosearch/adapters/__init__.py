# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0

"""Agent adapters used by the local autosearch runner."""

from __future__ import annotations

import importlib


def get(name: str):
    return importlib.import_module(f"adapters.{name}")
