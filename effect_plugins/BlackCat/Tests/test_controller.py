import json
import runpy
import sys
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

root = Path(__file__).resolve().parents[1]
manifest = json.loads((root / "parameters.json").read_text(encoding="utf-8"))
params = {p["id"]: p["name"] for p in manifest["parameters"]}
names = list(reversed(list(params.values())))
slots = {(5, 4): "Black Cat (VST3)", (5, 6): "Unrelated"}
values = {}


def write(value, index, track, slot):
    values[index, track, slot] = value


api = SimpleNamespace(
    isValid=lambda t, s: (t, s) in slots,
    getPluginName=lambda t, s: slots[t, s],
    getParamCount=lambda t, s: len(names),
    getParamName=lambda i, t, s: names[i],
    setParamValue=write,
    getParamValue=lambda i, t, s: values[i, t, s])
with patch.dict(sys.modules, plugins=api, mixer=SimpleNamespace(trackNumber=lambda: 5)):
    script = runpy.run_path(str(root / "FLStudio/BlackCat/device_BlackCat.py"))
assert script["PARAMETERS"] == params
get, set_value = script["get_normalized"], script["set_normalized"]


def cc(number, value):
    event = SimpleNamespace(data1=number, data2=value, handled=False)
    script["OnControlChange"](event)
    return event.handled


for number, key in script["CC_MAP"].items():
    assert cc(number, 80)
    expected = 1 if key in ("bypass", "oversampling") else 80 / 127
    assert values[names.index(params[key]), 5, 4] == get(key) == expected
assert cc(23, 63) and get("bypass") == 0
assert not cc(19, 127)
assert set_value("filter", 9) and get("filter") == 1
assert set_value("volume", -3) and get("volume") == 0
names.reverse()
assert set_value("filter", .3) and values[1, 5, 4] == .3
slots[5, 0] = "Black Cat"
assert not cc(20, 32) and get("distortion") is None
assert set_value("distortion", .9, 5, 0) and get("distortion", 5, 0) == .9
before = values.copy()
assert not set_value("distortion", .5, 5, 6)
assert not set_value("distortion", .5, 2, 0)
del slots[5, 0]
for value in (float("inf"), float("-inf"), float("nan")):
    assert not set_value("distortion", value)
names.append("Filter")
assert not cc(21, 127)
names.remove("Volume")
assert not cc(22, 0)
slots[5, 4] = "Black Cat Extra"
assert not cc(20, 32) and values == before
print("FL Studio mock: all five controls, ranges, slots, names and event handling OK")
