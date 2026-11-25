# Introduction

The Micro-Channel-Plate (MCP) Detector was delivered by Surface Concept. The
Karabo control device (`SurfaceConceptDelayLineDetector`) in this package talks
to a server provided by Surface Concept. This server must be installed and
running, for example on a control host. The configured IP address is the
address of the machine running that server.

The server manages the interaction with the Time to Digital Converter (TDC)
hardware. It also performs a position calibration on the measured x and y
coordinates, based on a provided calibration file. Only one client at a time
can be connected to the server.
