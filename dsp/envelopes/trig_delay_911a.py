"""Isolated software reference model for the Moog 911A dual trigger delay."""
from __future__ import annotations

import math
from enum import Enum

MAX_COUNTER_SAMPLES = 2_147_483_647


class TrigDelay911AError(ValueError):
    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


class DelayState(Enum):
    IDLE = "idle"
    DELAYING = "delaying"
    ACTIVE = "active"


class _DelayChannel:
    def __init__(self, delay_s: float, width_s: float) -> None:
        self.delay_s = float(delay_s)
        self.width_s = float(width_s)
        self.state = DelayState.IDLE
        self.counter = 0
        self.prev_trigger = False

    def reset(self) -> None:
        self.state = DelayState.IDLE
        self.counter = 0
        self.prev_trigger = False


def _to_sample_count(time_s: float, sample_rate_hz: float, *, minimum: int) -> int:
    scaled = time_s * sample_rate_hz
    if not math.isfinite(scaled) or scaled < 0.0 or scaled > MAX_COUNTER_SAMPLES:
        raise TrigDelay911AError("numeric_overflow", f"Counter outside int32 range: {scaled!r}")
    rounded = math.floor(scaled + 0.5)
    if rounded > MAX_COUNTER_SAMPLES:
        raise TrigDelay911AError("numeric_overflow", f"Rounded counter outside int32 range: {rounded!r}")
    return max(minimum, int(rounded))


class DualTriggerDelay911A:
    """Two independent trigger delay channels, indexed 0 and 1."""

    def __init__(self, sample_rate_hz: float = 48000.0) -> None:
        if not math.isfinite(sample_rate_hz) or sample_rate_hz <= 0.0:
            raise TrigDelay911AError("invalid_sample_rate", f"Invalid sample rate: {sample_rate_hz!r}")
        self.sample_rate_hz = float(sample_rate_hz)
        self.channels = [_DelayChannel(0.0, 0.01), _DelayChannel(0.0, 0.01)]

    def _check_channel(self, channel: int) -> _DelayChannel:
        if not isinstance(channel, int) or isinstance(channel, bool) or channel not in (0, 1):
            raise TrigDelay911AError("invalid_channel", f"Channel must be 0 or 1: {channel!r}")
        return self.channels[channel]

    def set_channel_times(self, channel: int, *, delay_s: float, width_s: float) -> None:
        ch = self._check_channel(channel)
        if not math.isfinite(self.sample_rate_hz) or self.sample_rate_hz <= 0.0:
            raise TrigDelay911AError("invalid_sample_rate", "Stored sample rate is invalid")
        if not math.isfinite(delay_s) or delay_s < 0.0:
            raise TrigDelay911AError("invalid_time", f"Invalid delay: {delay_s!r}")
        if not math.isfinite(width_s) or width_s <= 0.0:
            raise TrigDelay911AError("invalid_time", f"Invalid width: {width_s!r}")
        _to_sample_count(delay_s, self.sample_rate_hz, minimum=0)
        _to_sample_count(width_s, self.sample_rate_hz, minimum=1)
        ch.delay_s = float(delay_s)
        ch.width_s = float(width_s)

    def reset(self) -> None:
        for ch in self.channels:
            ch.reset()

    def process_sample(self, channel: int, trigger_in: int | bool = False) -> bool:
        ch = self._check_channel(channel)
        if not math.isfinite(self.sample_rate_hz) or self.sample_rate_hz <= 0.0:
            raise TrigDelay911AError("invalid_sample_rate", "Stored sample rate is invalid")
        delay_samples = _to_sample_count(ch.delay_s, self.sample_rate_hz, minimum=0)
        width_samples = _to_sample_count(ch.width_s, self.sample_rate_hz, minimum=1)
        trig_high = bool(trigger_in)
        rising_edge = trig_high and not ch.prev_trigger
        ch.prev_trigger = trig_high

        if rising_edge:
            if delay_samples == 0:
                ch.state = DelayState.ACTIVE
                ch.counter = width_samples
            else:
                ch.state = DelayState.DELAYING
                ch.counter = delay_samples

        if ch.state is DelayState.IDLE:
            return False
        if ch.state is DelayState.DELAYING:
            ch.counter -= 1
            if ch.counter <= 0:
                ch.state = DelayState.ACTIVE
                ch.counter = width_samples
            return False

        ch.counter -= 1
        if ch.counter <= 0:
            ch.state = DelayState.IDLE
            ch.counter = 0
        return True
