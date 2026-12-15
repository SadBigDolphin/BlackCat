#name=Black Cat
"""FL Studio MIDI script. Target the only Black Cat on the selected insert."""
import math
import mixer
import plugins

PARAMETERS = {
    "distortion": "Distortion",
    "filter": "Filter",
    "volume": "Volume",
    "bypass": "Bypass",
    "oversampling": "Oversampling",
}
CC_MAP = {20: "distortion", 21: "filter", 22: "volume",
          23: "bypass", 24: "oversampling"}
# Set this to a zero-based slot number to select between multiple instances.
SLOT = None


def _is_cat(track, slot):
    return (plugins.isValid(track, slot) and
            plugins.getPluginName(track, slot).strip().lower() in
            ("black cat", "black cat (vst3)", "black cat [vst3]", "black cat.vst3"))


def _resolve(parameter, track, slot):
    name = PARAMETERS.get(parameter)
    if name is None:
        return None
    if track is None:
        track = mixer.trackNumber()
    if track < 0:
        return None
    if slot is None:
        slot = SLOT
    if slot is None:
        slots = [i for i in range(10) if _is_cat(track, i)]
        if len(slots) != 1:
            return None
        slot = slots[0]
    elif not 0 <= slot < 10 or not _is_cat(track, slot):
        return None
    matches = [i for i in range(plugins.getParamCount(track, slot))
               if plugins.getParamName(i, track, slot).strip() == name]
    if len(matches) != 1:
        return None
    return matches[0], track, slot


def set_normalized(parameter, value, track=None, slot=None):
    if not math.isfinite(value):
        return False
    target = _resolve(parameter, track, slot)
    if target is None:
        return False
    if parameter in ("bypass", "oversampling"):
        value = float(value >= .5)
    plugins.setParamValue(max(0., min(1., float(value))), *target)
    return True


def get_normalized(parameter, track=None, slot=None):
    target = _resolve(parameter, track, slot)
    return None if target is None else plugins.getParamValue(*target)


def OnControlChange(event):
    parameter = CC_MAP.get(event.data1)
    if parameter and set_normalized(parameter, event.data2 / 127.):
        event.handled = True
