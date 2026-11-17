"""vMaNGOS / CMaNGOS-style table-name normalization.

This intentionally does not guess column semantics. The existing exporter remains the
single place that maps columns into the compact offline world model.
"""
from . import AdapterError


class MangosAdapter:
    profile_id = "vanilla"
    source_family = "mangos-classic"

    TABLE_ALIASES = {
        "creature_template": ("creature_template", "creature_template_classic"),
        "creature": ("creature", "creature_spawn"),
        "creature_loot_template": ("creature_loot_template",),
        "item_template": ("item_template",),
        "creature_questrelation": ("creature_questrelation",),
        "quest_template": ("quest_template",),
    }

    REQUIRED = ("creature_template", "creature")

    def normalize(self, tables):
        normalized = {}
        lower = {name.lower(): rows for name, rows in tables.items()}
        for canonical, aliases in self.TABLE_ALIASES.items():
            for alias in aliases:
                if alias.lower() in lower:
                    normalized[canonical] = lower[alias.lower()]
                    break
        missing = [name for name in self.REQUIRED if name not in normalized]
        if missing:
            raise AdapterError(
                "MaNGOS-compatible dump is missing required table(s): "
                + ", ".join(missing)
            )
        return normalized
