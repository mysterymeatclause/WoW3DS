#!/usr/bin/env python3
"""Small, dependency-free tests for the SQL adapter boundary (Phase 4)."""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from adapters import AdapterError, get_adapter

def main():
    ok = 0
    fail = 0
    def check(cond, what):
        nonlocal ok, fail
        if cond:
            ok += 1
        else:
            fail += 1
            print("FAIL:", what)

    tables = {"creature_template": [], "creature": []}
    v = get_adapter("vanilla").normalize(tables)
    check(v["creature_template"] == [] and v["creature"] == [], "vanilla normalizes MaNGOS tables")

    t = get_adapter("turtle").normalize(tables)
    check(t["creature_template"] == [] and t["creature"] == [], "turtle accepts verified MaNGOS family")

    aliased = {"creature_template_classic": [{"entry": 1}], "creature_spawn": [{"guid": 1}]}
    v2 = get_adapter("vanilla").normalize(aliased)
    check("creature_template" in v2 and "creature" in v2, "vanilla table aliases")

    try:
        get_adapter("turtle").normalize({"unknown_table": []})
        check(False, "turtle rejects an unknown schema")
    except AdapterError as exc:
        check("Turtle SQL schema is not recognized" in str(exc), "turtle unknown-schema message")

    try:
        get_adapter("vanilla").normalize({"creature": []})
        check(False, "vanilla rejects missing creature_template")
    except AdapterError:
        check(True, "vanilla missing-table error")

    print(f"ADAPTERS: {ok + fail} checks, {fail} failed -> {'PASS' if not fail else 'FAIL'}")
    return 1 if fail else 0

if __name__ == "__main__":
    sys.exit(main())
