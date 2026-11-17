"""Profile-aware SQL schema adapters for the WoW3DS offline exporter.

The adapters normalize table names only. Column interpretation and W3DO serialization stay
in export_offline_data.py until a real Turtle dump is available and its schema can be verified.
"""


class AdapterError(ValueError):
    pass


from .mangos import MangosAdapter
from .turtle import TurtleAdapter


def get_adapter(profile: str):
    if profile == "vanilla":
        return MangosAdapter()
    if profile == "turtle":
        return TurtleAdapter()
    raise AdapterError(f"unknown profile '{profile}'; expected vanilla or turtle")
