#pragma once

#include <QCamera>
#include <QElapsedTimer>
#include <QImage>
#include <QMediaCaptureSession>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVideoFrame>
#include <QVideoSink>

// QrScanner is exposed to QML as singleton "QrScanner" under "Cutie.QrScanner 1.0".
//
// Responsibilities:
//   - Manage the Qt6 Multimedia camera and feed frames to a QML VideoOutput.
//   - Throttle incoming video frames (~4 FPS) and decode QR codes via zxing-cpp.
//   - Also decode QR codes from an image file (useful for testing without a camera).
//   - Copy decoded text to the system clipboard and keep a simple recent-scans list.
class QrScanner : public QObject {
	Q_OBJECT

	Q_PROPERTY(QObject *videoSink READ videoSink WRITE setVideoSink NOTIFY videoSinkChanged)
	Q_PROPERTY(bool scanning READ scanning NOTIFY stateChanged)
	Q_PROPERTY(bool cameraAvailable READ cameraAvailable NOTIFY stateChanged)
	Q_PROPERTY(int cameraCount READ cameraCount NOTIFY stateChanged)
	Q_PROPERTY(QString cameraName READ cameraName NOTIFY stateChanged)
	Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
	Q_PROPERTY(QString lastResult READ lastResult NOTIFY resultChanged)
	Q_PROPERTY(QString lastResultType READ lastResultType NOTIFY resultChanged)
	Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)

public:
	explicit QrScanner(QObject *parent = nullptr);
	~QrScanner() override;

	QObject *videoSink() const { return m_videoSink; }
	void setVideoSink(QObject *sinkObj);

	bool scanning() const { return m_scanning; }
	bool cameraAvailable() const { return !m_cameras.isEmpty(); }
	int cameraCount() const { return m_cameras.size(); }
	QString cameraName() const;
	QString statusText() const { return m_statusText; }
	QString lastResult() const { return m_lastResult; }
	QString lastResultType() const { return m_lastResultType; }
	QVariantList history() const { return m_history; }

	Q_INVOKABLE void startScanning();
	Q_INVOKABLE void stopScanning();
	Q_INVOKABLE void switchCamera();
	Q_INVOKABLE void scanImageFile(const QUrl &fileUrl);
	Q_INVOKABLE void copyText(const QString &text);
	Q_INVOKABLE void clearResult();
	Q_INVOKABLE void clearHistory();

signals:
	void videoSinkChanged();
	void stateChanged();
	void resultChanged();
	void historyChanged();

private slots:
	void onVideoFrameChanged(const QVideoFrame &frame);

private:
	void openCamera(int index);
	void decodeImage(const QImage &image);
	void recordResult(const QString &text);
	static QString classifyResult(const QString &text);

	QMediaCaptureSession m_session;
	QCamera *m_camera = nullptr;
	QVideoSink *m_videoSink = nullptr;
	QList<QCameraDevice> m_cameras;
	int m_cameraIndex = 0;

	bool m_scanning = false;
	QElapsedTimer m_frameTimer;
	QString m_statusText;
	QString m_lastResult;
	QString m_lastResultType;
	QVariantList m_history;
};
