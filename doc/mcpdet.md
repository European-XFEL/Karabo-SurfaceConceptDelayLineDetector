# SurfaceConceptDelayLineDetector control device

`SurfaceConceptDelayLineDetector` controls the Surface Concept TDC through the
scTDC library. It provides raw event arrays for DAQ and configurable image and
histogram pipes for monitoring. The device starts in **OFF**; hardware
initialisation takes place when **Initialize** is pressed.

## Configure and initialise

While the device is OFF, select **Configuration** (`configType`):

| Configuration | Initialisation file |
| --- | --- |
| Static 1L | `tdc_gpx3_standard_1l.ini` |
| Static 4L | `tdc_gpx3_standard_4l.ini` |
| TimeResolved 1L | `tdc_gpx3_tr_1l.ini` |
| TimeResolved 4L | `tdc_gpx3_tr_4l.ini` |
| Simulation | `tdc_gpx3_sim.ini` |

The selected file must be present in the device server's working directory.
The installation script copies the configuration and calibration files to
`$KARABO/var/data`.

Set the event buffer size before initialisation. **Static Mode Buffer Size**
(`bufferSizeStatic`) defaults to 50,000 events. **Time Resolved Mode Buffer Size**
(`bufferSizeTimeResolved`), labelled **TR Buffer Size** in the main scene,
defaults to 2,000 events. Both accept values from 100 to 1,000,000. Simulation
uses a fixed buffer of 90,000 events.

Configure the **Pipe Settings** table (`pipeSettings`) before pressing
**Initialize** (`initTDC`). Successful initialisation opens the enabled pipes,
creates their output schema, sizes the DAQ arrays, and changes the state to
**ON**. The default pipe table is empty: add enabled rows to obtain monitoring
images or histograms.

To change the configuration, buffers, or pipes after initialisation, press
**Deinitialize** (`deinitTDC`) while ON. This closes the pipes and deinitialises
the TDC, returning the device to OFF.

## Acquire measurements

While ON, set **Exposure Time** (`exposureTime`) in milliseconds, from 1 to
10,000 ms; the default is 100 ms. Choose the acquisition mode:

- With **Continuous Mode** (`continuousMode`) enabled, acquisition continues
  until **Stop** is pressed. Continuous mode is enabled by default.
- With continuous mode disabled, **Number of Measurements** (`numMeasurements`)
  sets the number of exposures, from 1 to 10,000; the default is 100. For a
  single exposure, set this value to 1.

Press **Start** (`start`) to enter **ACQUIRING**. A finite acquisition returns to
ON when its measurements finish. **Stop** (`stop`) ends the acquisition loop
and returns the device to ON. Stop does not issue a hardware interrupt; an
in-progress exposure or pipe read can still finish. **Number of Measurements
Done** (`numMeasurementsDone`) reports acquisition progress.

Errors are reported in **Status** and put the device in **ERROR**. **Reset**
(`reset`) is available in ERROR and clears the status. It returns to OFF if
there is no valid TDC descriptor, or to ON if the TDC remains initialised.
Reset does not reconnect or reinitialise the hardware. After returning to OFF,
correct the reported configuration problem and press Initialize again.

## Pipe settings and monitoring output

Each enabled table row defines a pipe. Names must be unique, including disabled
rows. Output property names use the lowercase pipe name: a pipe named `XY`
appears at `output.schema.data.xy`.

| Column | Meaning and default |
| --- | --- |
| Enabled (`enabled`) | Open this pipe during initialisation; default enabled. |
| Name (`name`) | Output name; default `XY`. |
| Type (`type`) | `XY`, `XT`, `YT`, or `Histogram`; default `XY`. |
| Pixel Depth (`pixelDepth`) | Library buffer format: `BS8`, `BS16`, `BS32`, `BS64`, `F32`, or `F64`; default `BS32`. The current readout interprets buffers as 32-bit unsigned counts, so use `BS32`. |
| Modulo (`modulo`) | Value passed to the scTDC pipe; default 0. |
| Channel (`channel`) | Channel selection passed to scTDC; default -1. |
| XY Offset (`xyOffset`) | Two spatial offsets; default `[0, 0]`. |
| XY Size (`xySize`) | Two spatial sizes; default `[494, 494]`. |
| T Offset (`tOffset`) | Time offset in nanoseconds; default 0. |
| T Size (`tSize`) | Time range in nanoseconds; default 10. |
| Binning X/Y/T (`binningX`, `binningY`, `binningT`) | Power-of-two binning factors; defaults 8, 8, and 524,288. |
| Accumulation (`accumulation`) | Library pipe accumulation time in milliseconds; default 0. |
| Pipe Read Timeout (`readTimeout`) | Timeout for a pipe read, from 1 to 10,000 ms; default 1,000 ms. |

For XT, YT, and Histogram pipes, the number of time bins is calculated from
T Size, the TDC bin size, and Binning T. Initialisation fails if this resolves
to zero; increase T Size or reduce Binning T. Image pipes also have an
initialisation check rejecting estimated allocations above 1 GB per pipe.

The dynamically created **Pipe Output** channel (`output`) contains images
for XY, XT, and YT pipes, and double-precision count vectors for Histogram
pipes. Companion properties `<name>X` and, for images, `<name>Y` contain axis
vectors. **Image Scale** (`imageScale`, default 1,000) multiplies image counts
before averaging; histogram counts are not scaled.

## Running average

**Running Average Window** (`numMeasToIntegrate`) is labelled **Measurements to
Integrate** in both scenes. It accepts 1 to 10,000 and defaults to 1,000. Each
new pipe readout updates the displayed result using:

```text
average = new_value / window + previous_average * (1 - 1 / window)
```

This is an exponential running average, initialised with zeros. A window of 1
shows the latest measurement without averaging. The window can be changed in
ON or OFF. **Integrated Measurements** (`numIntegratedMeas`) counts updates
since the last clear and is capped at the window size.

Every Start clears the average. **Clear Integrated Measurements**
(`clearIntegratedMeas`) also clears the stored image and histogram averages.
The cleared results and counter become visible as subsequent data and
statistics updates arrive. If **Reset Integrated Measurements**
(`resetIntegratedMeas`) is enabled, the device clears the average before the
next readout after the window has been reached. Otherwise, the average
continues updating after the counter reaches its cap.

## Scenes and statistics

The main scene (`scene`) groups configuration and pipe settings, acquisition
controls, status, and statistics on the left, with the XY image on the right.
It also provides the averaging controls and a **Pipes** link. That link opens
`pipe_scene`, which displays XY, XT, YT, and Histogram results together with
measurement and averaging controls.

The supplied scenes bind to pipes named `xy`, `xt`, `yt`, and `histogram`.
Create enabled rows with those names and matching types for the corresponding
plots to receive data. Other pipe names are supported by the device but
require scene bindings to their generated output properties.

The main scene displays **Num Events**, **Buffer Used**, **Max counts**,
**Counts per Second**, **Ratio**, and the **Counts Read** bar graph. Further
statistics, including CPU/FPGA event counts, received counts, and the TDC bin
size in nanoseconds, are available under `stats`. Ratio is the CPU DLD event
count divided by the largest Counts Read value, or zero when that maximum is
zero. Statistics are updated through the TDC callbacks associated with DAQ
publication; they are not a separate live event stream.

## Raw DAQ output

The **DAQ Output** channel (`daqOutput`) carries fixed-size, one-dimensional
arrays under `data`:

| Field | Type | Content |
| --- | --- | --- |
| `x`, `y` | `uint16` | Event coordinates from the TDC. |
| `t` | `uint64` | TDC event time value (`sum`). |
| `channel` | `uint32` | Event channel. |
| `subdevice` | `uint32` | Event subdevice. |
| `starterCounter` | `uint64` | Event start counter, labelled Pulse ID. |
| `pulseIDSubDevice0` | `uint64` | Start counters collected for subdevice 0. |
| `pulseIDSubDevice1` | `uint64` | Start counters collected for subdevice 1. |

Array lengths are set to the selected event buffer size during initialisation.
Unused entries are zero-filled. The current schema does not include a master
reset counter field.

At the end-of-measurement callback, time-resolved mode publishes DAQ data every
time; static mode publishes when the Karabo train ID has changed since the
last publication. Static measurements can therefore share a raw-event buffer
until a new train ID is observed. Time-resolved mode retains only the first
accepted event callback batch between publications.

If an incoming event batch would exceed the buffer, that batch is discarded
and Status reports **Unable to store dld events in buffer. Increase the buffer
size.** Acquisition is not automatically interrupted. Stop, deinitialise, and
increase the relevant buffer before initialising again.

## Simulation

Select **Simulation** while OFF, then use the same Initialize, Start, Stop,
and Deinitialize controls. The supplied simulation INI file reads
`/tmp/bulk.txt`; the installation script copies `data/bulk.txt` there. The
acquisition loop includes a delay equal to Exposure Time for each simulated
measurement. Simulation uses the same pipe processing and DAQ output paths,
with its fixed 90,000-event buffer.
