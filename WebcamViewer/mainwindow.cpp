#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>
#include <QUrl>
#include <QCameraInfo>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_durationTimer = new QTimer(this);
    m_durationTimer->setInterval(500);
    connect(m_durationTimer, &QTimer::timeout, this, &MainWindow::updateRecordingDuration);

    connect(ui->cameraCombo,  QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onCameraChanged);
    connect(ui->startStopBtn, &QPushButton::clicked, this, &MainWindow::onStartStopClicked);
    connect(ui->snapshotBtn,  &QPushButton::clicked, this, &MainWindow::onSnapshotClicked);
    connect(ui->recordBtn,    &QPushButton::clicked, this, &MainWindow::onRecordClicked);

    populateCameraList();
    qDebug() << "Available cameras:" << QCameraInfo::availableCameras();
    for (const auto &cam : QCameraInfo::availableCameras()) {
        qDebug() << "Camera:" << cam.deviceName() << cam.description();
    }
}

MainWindow::~MainWindow()
{
    if (m_camera)
        m_camera->stop();
    delete ui;
}

void MainWindow::populateCameraList()
{
    ui->cameraCombo->blockSignals(true);
    ui->cameraCombo->clear();

    const QList<QCameraInfo> cameras = QCameraInfo::availableCameras();

    if (cameras.isEmpty()) {
        ui->cameraCombo->addItem("No cameras found");
        ui->startStopBtn->setEnabled(false);
        statusBar()->showMessage("No camera devices detected.");
    } else {
        for (const QCameraInfo &info : cameras)
            ui->cameraCombo->addItem(info.description(), QVariant::fromValue(info));
        statusBar()->showMessage(QString("%1 camera(s) found.").arg(cameras.size()));
    }

    ui->cameraCombo->blockSignals(false);
}

void MainWindow::setupCamera(const QCameraInfo &info)
{
    if (m_camera) {
        m_camera->stop();
        delete m_imageCapture;
        m_imageCapture = nullptr;
        delete m_recorder;
        m_recorder = nullptr;
        delete m_camera;
        m_camera = nullptr;
    }

    m_camera = new QCamera(info, this);

    m_imageCapture = new QCameraImageCapture(m_camera, this);
    m_imageCapture->setCaptureDestination(QCameraImageCapture::CaptureToFile);

    m_recorder = new QMediaRecorder(m_camera, this);

    m_camera->setViewfinder(ui->viewfinder);

    connect(m_camera,       QOverload<QCamera::Error>::of(&QCamera::error),
            this, &MainWindow::onCameraError);
    connect(m_recorder,     QOverload<QMediaRecorder::Error>::of(&QMediaRecorder::error),
            this, &MainWindow::onRecorderError);
    connect(m_imageCapture, &QCameraImageCapture::imageSaved,
            this, &MainWindow::onImageSaved);
    connect(m_imageCapture, QOverload<int, QCameraImageCapture::Error, const QString &>::of(
                &QCameraImageCapture::error),
            this, &MainWindow::onImageCaptureError);
    connect(m_recorder, &QMediaRecorder::stateChanged,
            this, &MainWindow::onRecorderStateChanged);
}

void MainWindow::onStartStopClicked()
{
    if (!m_streaming) {
        int idx = ui->cameraCombo->currentIndex();
        if (idx < 0) return;

        QCameraInfo info = ui->cameraCombo->currentData().value<QCameraInfo>();
        if (info.isNull()) {
            QMessageBox::warning(this, "No Camera", "Please select a valid camera.");
            return;
        }

        setupCamera(info);
        m_camera->start();

        ui->viewfinder->show();
        ui->placeholderLabel->hide();

        m_streaming = true;
        ui->startStopBtn->setText("Stop");
        ui->snapshotBtn->setEnabled(true);
        ui->recordBtn->setEnabled(true);
        ui->cameraCombo->setEnabled(false);
        statusBar()->showMessage("Streaming from: " + info.description());

    } else {
        if (m_recording)
            m_recorder->stop();

        m_camera->stop();
        resetToStopped();
        statusBar()->showMessage("Stream stopped.");
    }
}

void MainWindow::onSnapshotClicked()
{
    if (!m_imageCapture || !m_streaming) return;

    if (!m_imageCapture->isReadyForCapture()) {
        QMessageBox::information(this, "Not Ready", "Camera is not ready yet. Please wait a moment.");
        return;
    }

    QString dir       = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString path      = dir + "/webcam_" + timestamp + ".jpg";

    m_imageCapture->capture(path);
    statusBar()->showMessage("Saving snapshot...");
}

void MainWindow::onRecordClicked()
{
    if (!m_recorder || !m_streaming) return;

    if (!m_recording) {
        QString dir       = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
        QString path      = dir + "/webcam_" + timestamp + ".mp4";

        m_recorder->setOutputLocation(QUrl::fromLocalFile(path));
        m_recorder->record();

        m_recording = true;
        ui->recordBtn->setText("Stop Rec");
        m_elapsed.start();
        m_durationTimer->start();
        statusBar()->showMessage("Recording to: " + path);

    } else {
        m_recorder->stop();
    }
}

void MainWindow::onCameraChanged(int index)
{
    if (index < 0 || m_streaming) return;
    QCameraInfo info = ui->cameraCombo->itemData(index).value<QCameraInfo>();
    if (!info.isNull())
        statusBar()->showMessage("Selected: " + info.description());
}

void MainWindow::onCameraError(QCamera::Error /*error*/)
{
    QString detail = m_camera ? m_camera->errorString() : QString();
    QString msg    = "Camera error";

    if (detail.contains("busy", Qt::CaseInsensitive) || detail.contains("use", Qt::CaseInsensitive))
        msg = "Camera is already in use by another application.";

    QMessageBox::critical(this, "Camera Error", msg + (detail.isEmpty() ? "" : "\n\n" + detail));
    resetToStopped();
    statusBar()->showMessage("Camera error.");
}

void MainWindow::onRecorderError(QMediaRecorder::Error /*error*/)
{
    QString detail = m_recorder ? m_recorder->errorString() : QString();
    QMessageBox::warning(this, "Recording Error", "Recording failed.\n\n" + detail);

    m_recording = false;
    m_durationTimer->stop();
    ui->recordBtn->setText("Record");
    ui->recordLabel->clear();
}

void MainWindow::onImageSaved(int /*id*/, const QString &fileName)
{
    statusBar()->showMessage("Snapshot saved: " + fileName);
}

void MainWindow::onImageCaptureError(int /*id*/, QCameraImageCapture::Error /*error*/, const QString &message)
{
    QMessageBox::warning(this, "Snapshot Error", message);
}

void MainWindow::onRecorderStateChanged(QMediaRecorder::State state)
{
    if (state == QMediaRecorder::StoppedState && m_recording) {
        m_recording = false;
        m_durationTimer->stop();
        ui->recordBtn->setText("Record");
        ui->recordLabel->clear();
        statusBar()->showMessage("Recording saved: " + m_recorder->outputLocation().toLocalFile());
    }
}

void MainWindow::updateRecordingDuration()
{
    if (!m_recording) return;
    qint64 secs = m_elapsed.elapsed() / 1000;
    ui->recordLabel->setText(QString("● %1:%2")
        .arg(secs / 60, 2, 10, QChar('0'))
        .arg(secs % 60, 2, 10, QChar('0')));
}

void MainWindow::resetToStopped()
{
    m_streaming = false;
    m_recording = false;
    m_durationTimer->stop();
    ui->startStopBtn->setText("Start");
    ui->snapshotBtn->setEnabled(false);
    ui->recordBtn->setEnabled(false);
    ui->recordBtn->setText("Record");
    ui->recordLabel->clear();
    ui->cameraCombo->setEnabled(true);
    ui->viewfinder->hide();
    ui->placeholderLabel->show();
}
