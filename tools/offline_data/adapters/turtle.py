"""Turtle WoW SQL adapter boundary.

Do not hard-code guessed Turtle-only columns here. Turtle's server/database schema must be
identified from the actual dump supplied by the project owner. Until then this adapter accepts
the verified MaNGOS-compatible table family and emits an explicit error for unknown layouts.
"""
from .mangos import MangosAdapter
from . import AdapterError


class TurtleAdapter(MangosAdapter):
    profile_id = "turtle"
    source_family = "turtle-wow"

    def normalize(self, tables):
        try:
            return super().normalize(tables)
        except AdapterError as exc:
            names = ", ".join(sorted(tables.keys())[:40])
            raise AdapterError(
                "Turtle SQL schema is not recognized yet. The current adapter supports only "
                "the verified MaNGOS-compatible table family. Provide the actual Turtle dump "
                "or its CREATE TABLE definitions to add exact column/table mappings. "
                f"Tables seen: {names}"
            ) from exc
