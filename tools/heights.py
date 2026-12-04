import matplotlib.pyplot as plt

# not pushing log file b/c its 12 mb
log = "measurements/120426_overnight.log"

p, base, rel, h, floor, dirs = [], [], [], [], [], []

for line in open(log):
    parts = line.split()
    if line.startswith("pressure ="):
        p.append(float(parts[2]))
    elif line.startswith("base pressure ="):
        base.append(float(parts[3]))
    elif line.startswith("relative height ="):
        rel.append(float(parts[3]))
    elif line.startswith("height above LL2 ="):
        h.append(float(parts[4]))
    elif line.startswith("floor ="):
        floor.append(int(parts[2]))
    elif line.startswith("direction ="):
        dirs.append(int(parts[2]))

print("non-zero direction count:", sum(d != 0 for d in dirs))

plt.rcParams["lines.linewidth"] = 0.5

fig, axs = plt.subplots(3, 1, sharex=True)

axs[0].plot(p, label="pressure")
axs[0].plot(base, label="base pressure")
axs[0].set_ylabel("hPa")
axs[0].legend()

axs[1].plot(h, label="height above LL2")
axs[1].set_ylabel("meters")
axs[1].legend()

axs[2].plot(floor, label="floor")
axs[2].set_ylabel("floor")
axs[2].legend()

plt.show()

