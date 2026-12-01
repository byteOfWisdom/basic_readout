import numpy as np
from matplotlib import pyplot as plt
from sys import argv

if __name__ == "__main__":
    file = open(argv[1], "rb")
    data = file.read()
    # propably data contains a series of unsigned 32 bit integers
    # result = [chunk for chunk in data[:-4096 * 4:4]]
    result = [chunk for chunk in data[::4]]
    print(sum(result))
    print(sum(result[-4096:]))
    # plt.hist(result, 256)
    # plt.stairs(result, np.arange(0, 1 + len(result)))
    plt.plot(result)
    plt.show() 
