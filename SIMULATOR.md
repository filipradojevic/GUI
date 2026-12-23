# Simulator section

The Battery Software Simulator ([OpenEPT/BSS](https://github.com/OpenEPT/BSS)) is built into the GUI as its own section: a **Simulator** menu in the main window, next to About. It does not touch the device workflow.

| Menu entry | What it does |
|---|---|
| Battery simulator... | The BSS simulator window as in the BSS repo: simulated current, battery model, platform, SoC algorithms |
| Algorithms on measured data... | The same algorithm block (`openept_algo.h`) on **measured** voltage and current, from a file or live from a connected device |

## Algorithms on measured data

Two sources, one input. Both end in `MeasuredAlgoRunner::onVoltageCurrentSamples(voltage, current, voltageKeys, currentKeys)`, which has the same signature and units as `Device::sigVoltageCurrentSamplesReceived` (V, mA, ms):

- **File**: an OpenEPT recording (`Voltage,VolTime,Current,CurTime`, as written by the device window) or a BSS-DataStorage dataset (`time_s,i_meas_A,v_meas_V[,soc_true]`). With `soc_true` the window plots the reference and shows RMSE and max error per algorithm.
- **Device (live)**: pick a connected device and press Start, then start the acquisition in the device window. The window connects to that device's `sigVoltageCurrentSamplesReceived`, the same signal the device window plots.

Processing: samples are averaged into 10 ms bins (the simulator's sample period), and every algorithm runs every N bins (default from the BSS-DataStorage flags: Adaptive 3, K0 100, K2 10000, CC 1). Each run gets the last bin's current and voltage, the mean current since the previous run, and dt. Battery parameters come from `BSS-DataStorage/inputs/battery` (`parameters.csv`, `ocv_poly_10.csv`), found through `BSS_DATA_STORAGE` or `~/BSS-DataStorage`. Results can be saved to CSV.

The algorithms expect current > 0 for discharge; there is a checkbox to invert the sign.

## Build

Everything is in `Source/Simulator.pri`, included at the end of `OpenEPT.pro`. `qmake CONFIG+=no_simulator` builds the GUI without it. The Algo library is prebuilt (`libs/linux/libalgo.a`, `libs/win/libalgo.a`, header `libs/include/algo/openept_algo.h`, see `libs/README_algo.md`).

## Keeping in sync with BSS

`Source/Processing/Simulator` and `Source/Windows/Simulator` are copied from BSS unchanged, except:

- `Windows/Simulator/SimPlot.*` is the BSS `Windows/Plot/plot.*` renamed to `SimPlot`, because the GUI's own `Plot` class has diverged. `SimulatorWindow.*` include it instead of `Windows/Plot/plot.h`.
- GUI-only files: `MeasurementFile.*`, `MeasuredAlgoRunner.*`, `MeasuredAlgoWnd.*`, `SimulatorSection.*`.

To update from BSS, copy those two folders over (keep the GUI-only files) and re-apply the `Plot` -> `SimPlot` rename in `SimulatorWindow.*`.
