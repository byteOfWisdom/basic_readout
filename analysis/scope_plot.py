import numpy as np
import std
import scipy

from matplotlib import pyplot as plt
from sys import argv
from collections import namedtuple as nt
from glob import glob
import warnings
warnings.simplefilter('error')

def smooth_step(x: float, at: float, steepness: float) -> float:
    return 0.5 * (1 + scipy.special.erf((x - at) / (2 * steepness)))


def step(x: float) -> float:
    return np.heaviside(x, 0.)


def exp_decay(x: float, tau: float) -> float:
    return np.exp(-x / tau)


def exp_rise(x, tau):
    return 1 - np.exp(-x / tau)


def full_pulse(x, amp, t0, rise, decay, b):
    try:
        return b + step(x - t0) * exp_rise(x - t0, rise) * exp_decay(x - t0, decay) * amp
    except Exception as _:
        print(x, amp, t0, rise, decay, b)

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
    fit = "fit" in argv
    amps = []
    rts = []
    for file in files:
        time, voltage = np.genfromtxt(file, unpack=True, skip_header=12, delimiter=",")
        rough_amp = max(voltage) - min(voltage)
        rise_time = cal_rise_time(time, voltage)
        rts.append(rise_time.time)
        plt.plot(time, voltage, alpha=0.75)
        if fit:
            p0 = [rough_amp, 0, rise_time.time, 1e-5, min(voltage)]
            lower_bounds = [0, -np.inf, 1e-10, 1e-10, 0]
            upper_bounds = [10 * rough_amp, 1e-3, 1e-3, 1, 10 * min(voltage)]
            bounds = (lower_bounds, upper_bounds)
            res, _ = std.curve_fit(full_pulse, time, voltage, p0=p0, maxfev=100, bounds=bounds)
            amps.append(res.amp)
            print(res)
            std.default.plt_func(full_pulse, res, xrange=(min(time), max(time)))
    print(np.average(rts))
    print(np.var(rts))
    std.default.plt_finish("time relative to trigger / s", "voltage / V")
