# ─────────────────────────────────────────────────────────────────────────────
# Simulator section of the OpenEPT GUI
#
# The Battery Software Simulator is its own repository (OpenEPT/BSS), included
# as the git submodule Source/Simulator:
#     git submodule update --init Source/Simulator
# This file builds the simulator part of that repository (Processing/Simulator,
# Windows/Simulator, the prebuilt Algo library) into the GUI. The GUI itself
# only adds Windows/SimulatorSection (the "Simulator" menu and the connected
# devices for the live data source).
#
# OpenEPT.pro includes this file; qmake CONFIG+=no_simulator builds the GUI
# without it.
# ─────────────────────────────────────────────────────────────────────────────

BSS = $$PWD/Simulator
!exists($$BSS/Source/Processing/Simulator/SimulatorContainer.h) {
    error("Simulator submodule missing: run  git submodule update --init Source/Simulator  (or build with CONFIG+=no_simulator)")
}

DEFINES     += OPENEPT_SIMULATOR
INCLUDEPATH += $$BSS/Source $$BSS/libs/include/algo
DEPENDPATH  += $$BSS/Source $$BSS/libs/include/algo

# Algo (SoC estimation): prebuilt static library from the BSS repository
unix:!macx {
    LIBS           += $$BSS/libs/linux/libalgo.a -lm
    PRE_TARGETDEPS += $$BSS/libs/linux/libalgo.a
}
win32 {
    LIBS           += $$BSS/libs/win/libalgo.a
    PRE_TARGETDEPS += $$BSS/libs/win/libalgo.a
}

SIM = $$BSS/Source
SOURCES += \
    $$SIM/Processing/Simulator/Algo.cpp \
    $$SIM/Processing/Simulator/AlgoRegistry.cpp \
    $$SIM/Processing/Simulator/UserAlgos/user_algos.c \
    $$SIM/Processing/Simulator/UserAlgos/example_cc.c \
    $$SIM/Processing/Simulator/BatteryCurrentGenerator.cpp \
    $$SIM/Processing/Simulator/BatteryModel.cpp \
    $$SIM/Processing/Simulator/NoiseGenerator.cpp \
    $$SIM/Processing/Simulator/PlatformCurrent.cpp \
    $$SIM/Processing/Simulator/SimulatorContainer.cpp \
    $$SIM/Processing/Simulator/SimulatorInputProcessing.cpp \
    $$SIM/Processing/Simulator/SocReference.cpp \
    $$SIM/Processing/Simulator/TimeTable.cpp \
    $$SIM/Processing/Simulator/VoltageEstimator.cpp \
    $$SIM/Processing/Simulator/MeasurementFile.cpp \
    $$SIM/Processing/Simulator/MeasuredAlgoRunner.cpp \
    $$SIM/Windows/Simulator/SimulatorWindow.cpp \
    $$SIM/Windows/Simulator/DockTitleBar.cpp \
    $$SIM/Windows/Simulator/LogConsole.cpp \
    $$SIM/Windows/Simulator/SimPlot.cpp \
    $$PWD/Windows/SimulatorSection/SimulatorSection.cpp

HEADERS += \
    $$SIM/Processing/Simulator/Algo.h \
    $$SIM/Processing/Simulator/AlgoRegistry.h \
    $$SIM/Processing/Simulator/UserAlgos/user_algos.h \
    $$SIM/Processing/Simulator/BatteryCurrentGenerator.h \
    $$SIM/Processing/Simulator/BatteryModel.h \
    $$SIM/Processing/Simulator/NoiseGenerator.h \
    $$SIM/Processing/Simulator/PlatformCurrent.h \
    $$SIM/Processing/Simulator/SimulatorContainer.h \
    $$SIM/Processing/Simulator/SimulatorInputProcessing.h \
    $$SIM/Processing/Simulator/SimulatorTypes.h \
    $$SIM/Processing/Simulator/SocReference.h \
    $$SIM/Processing/Simulator/TimeTable.h \
    $$SIM/Processing/Simulator/VoltageEstimator.h \
    $$SIM/Processing/Simulator/MeasurementFile.h \
    $$SIM/Processing/Simulator/MeasuredAlgoRunner.h \
    $$SIM/Windows/Simulator/SimulatorWindow.h \
    $$SIM/Windows/Simulator/DockTitleBar.h \
    $$SIM/Windows/Simulator/LogConsole.h \
    $$SIM/Windows/Simulator/SimPlot.h \
    $$PWD/Windows/SimulatorSection/SimulatorSection.h

RESOURCES += $$PWD/simulator.qrc
