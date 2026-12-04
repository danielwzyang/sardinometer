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

axs[0].invert_yaxis()
axs[0].plot(p, label="pressure")
axs[0].plot(base, label="base pressure")
axs[0].set_ylabel("hPa")
axs[0].legend()

base_pressure = p[0]
haxis = axs[0].secondary_yaxis(
    "right",
    functions=(
        lambda pressure: 44330 * (1 - (pressure / base_pressure) ** 0.1903), # forward function
        lambda height: base_pressure * (1 - height / 44330) ** 5.255, # inverse function
    ),
)
haxis.set_ylabel("height drift (m)")

axs[1].plot(h, label="height above LL2")
axs[1].set_ylabel("meters")
axs[1].legend()

axs[2].plot(floor, label="floor")
axs[2].set_ylabel("floor")
axs[2].legend()

plt.show()

