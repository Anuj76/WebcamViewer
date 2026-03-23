# Webcam Viewer

A desktop application built with **Qt 5.14** and **C++11** that captures and displays live video from a system webcam.

## Features

- Lists all available cameras via `QCameraInfo::availableCameras()`
- Camera selector dropdown (supports multiple cameras)
- Start / Stop stream toggle
- Live viewfinder via `QCameraViewfinder`
- **Snapshot** — saves a JPEG to the system Pictures folder
- **Record** — records an MP4 to the system Movies/Videos folder with a live duration counter
- Error handling for camera-not-found, camera-in-use, and recorder failures
- UI stays fully responsive (Qt media pipeline runs on its own threads)

## Requirements

- **Qt 5.14** or any Qt 5.x release (does not use Qt 6 APIs)
- qmake (bundled with Qt)
- C++11-capable compiler

## Build & Run

### Qt Creator

1. Open `WebcamViewer.pro` in Qt Creator.
2. Select a Qt 5.x kit.
3. Press **Run** (Ctrl+R).

### Command Line

```bash
qmake WebcamViewer.pro
make          # Linux / macOS
# nmake       # Windows (MSVC)
./WebcamViewer
```

### Linux — GStreamer plugins

Qt Multimedia on Linux uses GStreamer. Install the required plugins if video doesn't play:

```bash
sudo apt install \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad \
    gstreamer1.0-libav
```

### macOS

Camera permission is requested automatically on first launch.

### Windows

Run `windeployqt WebcamViewer.exe` after building to bundle Qt DLLs for distribution.

## Project Structure

```
WebcamViewer/
├── main.cpp          — Entry point
├── mainwindow.h      — Class declaration
├── mainwindow.cpp    — All application logic
├── mainwindow.ui     — UI layout (Qt Designer)
└── WebcamViewer.pro  — qmake project file
```

## Approach

The application uses the Qt 5 Multimedia API:

- `QCamera` — device control (start/stop)
- `QCameraViewfinder` — hardware-accelerated live preview (declared in the `.ui` file)
- `QCameraImageCapture` — JPEG snapshot to file
- `QMediaRecorder` — MP4 video recording to file
- `QCameraInfo` — enumerates available camera devices

All media operations run on Qt's internal threads. The main thread only handles UI events, so the interface never blocks.

## Assumptions & Limitations

- Tested with Qt 5.14 and Qt 5.15.
- Recording output format is MP4 (H.264). On Linux this requires the `gstreamer1.0-libav` plugin. A warning dialog is shown if encoding fails.
- Camera resolution and frame rate use the device default. Resolution selection was left out intentionally to keep the UI simple.
- There is no preview thumbnail for snapshots — the saved file path is shown in the status bar.
