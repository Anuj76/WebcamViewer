#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCamera>
#include <QCameraViewfinder>
#include <QCameraImageCapture>
#include <QMediaRecorder>
#include <QTimer>
#include <QElapsedTimer>
#include <QCameraInfo>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStartStopClicked();
    void onSnapshotClicked();
    void onRecordClicked();
    void onCameraChanged(int index);
    void onCameraError(QCamera::Error error);
    void onRecorderError(QMediaRecorder::Error error);
    void onImageSaved(int id, const QString &fileName);
    void onImageCaptureError(int id, QCameraImageCapture::Error error, const QString &message);
    void updateRecordingDuration();
    void onRecorderStateChanged(QMediaRecorder::State state);

private:
    void populateCameraList();
    void setupCamera(const QCameraInfo &info);
    void resetToStopped();

    Ui::MainWindow       *ui;
    QCamera              *m_camera         = nullptr;
    QCameraImageCapture  *m_imageCapture   = nullptr;
    QMediaRecorder       *m_recorder       = nullptr;

    QTimer               *m_durationTimer  = nullptr;
    QElapsedTimer         m_elapsed;

    bool m_streaming  = false;
    bool m_recording  = false;
};

#endif
