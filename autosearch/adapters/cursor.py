# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0

"""Cursor adapter entry point.

The loop currently invokes cursor-agent directly. This module is kept as the
adapter boundary so Claude and OpenCode can be added without changing the
experiment protocol.
"""

COMMAND = "cursor-agent"
