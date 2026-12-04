import numpy as np
from matplotlib import pyplot as plt
from sys import argv
import std
import scipy
from collections import namedtuple as nt
from glob import glob


def smooth_step(x: float, at: float, steepness: float) -> float:
    return 0.5 * (1 + scipy.special.erf((x - at) / (2 * steepness)))

def step(x: float) -> float:
    return np.heaviside(x, 1.)

def exp_decay(x: float, tau: float) -> float:
    return np.exp(-x / tau)

def exp_rise(x, tau):
    return 1 - np.exp(-x / tau)

def norm_pulse(x, rise, decay):
    res = step(x) * exp_rise(x, rise) * exp_decay(x, decay)
    return res / np.max(res)


def full_pulse(x, amp, t0, rise, decay, b):
    return b + step(x - t0) * exp_rise(x - t0, rise) * exp_decay(x - t0, decay) * amp
    # return b + amp * norm_pulse(x - t0, rise, decay)


def pulse_shape(x, amp, t0, rise, b):
    return (amp * smooth_step(x, t0, rise)) + b


def cal_rise_time(t, v):
    offset = min(v)
    v = v - offset
    low_part = t[v <= 0.1 * max(v)]
    high_part = t[v >= 0.9 * max(v)]
    return nt("RiseTime", ["time", "start", "end"])(min(high_part) - max(low_part), max(low_part), min(high_part))


if __name__ == "__main__":
    files = glob(argv[1] + "*.csv")
    amps = []
    for file in files:
        time, voltage = np.genfromtxt(file, unpack=True, skip_header=12, delimiter=",")
        rise_time = cal_rise_time(time, voltage)
        rough_amp = max(voltage) - min(voltage)
        # p0 = [rough_amp, 0, rise_time.time, min(voltage)]
        # res, _ = std.curve_fit(pulse_shape, time, voltage, p0=p0)
        p0 = [rough_amp, 0, rise_time.time, 1e-5, min(voltage)]
        res, _ = std.curve_fit(full_pulse, time, voltage, p0=p0, maxfev=100)
        amps.append(res.amp)
        print(rise_time)
        print(res)
        plt.plot(time, voltage, alpha=0.5)
        std.default.plt_func(full_pulse, res, xrange=(min(time), max(time)))
        # plt.plot(time - res.t0, voltage - res.b, alpha=0.5)
        # std.default.plt_func(lambda x, a, _, rise, b: pulse_shape(x, a, 0, rise, b) - res.b, res, xrange=(min(time), max(time)))
        # plt.vlines([rise_time.start, rise_time.end], min(voltage), max(voltage))
    std.default.plt_finish("time relative to trigger / s", "voltage / v")
