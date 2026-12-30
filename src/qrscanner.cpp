#include "qrscanner.h"

#include <QClipboard>
#include <QDateTime>
#include <QDebug>
#include <QGuiApplication>
#include <QMediaDevices>

#ifdef HAVE_ZXING
#include <ZXing/ReadBarcode.h>
#endif

namespace {

// Decode at most once every 250ms (~4 FPS) to keep CPU usage low on mobile devices.
constexpr qint64 kDecodeIntervalMs = 250;

} // namespace

QrScanner::QrScanner(QObject *parent)
	: QObject(parent)
{
	m_cameras = QMediaDevices::videoInputs();
	if (m_cameras.isEmpty()) {
		m_statusText = tr("No camera detected. You can still scan from an image file.");
	} else {
		m_statusText = tr("Point camera at a QR code");
		openCamera(0);
	}
}

QrScanner::~QrScanner()
{
	stopScanning();
}

QString QrScanner::cameraName() const
{
	if (m_cameraIndex >= 0 && m_cameraIndex < m_cameras.size())
		return m_cameras[m_cameraIndex].description();
	return tr("No Camera");
}

void QrScanner::setVideoSink(QObject *sinkObj)
{
	auto *sink = qobject_cast<QVideoSink *>(sinkObj);
	if (m_videoSink == sink)
		return;

	if (m_videoSink)
		disconnect(m_videoSink, &QVideoSink::videoFrameChanged, this, &QrScanner::onVideoFrameChanged);

	m_videoSink = sink;
	m_session.setVideoSink(m_videoSink);

	if (m_videoSink)
		connect(m_videoSink, &QVideoSink::videoFrameChanged, this, &QrScanner::onVideoFrameChanged);

	emit videoSinkChanged();

	if (m_videoSink && m_camera)
		startScanning();
}

void QrScanner::openCamera(int index)
{
	if (index < 0 || index >= m_cameras.size())
		return;

	if (m_camera) {
		m_camera->stop();
		m_session.setCamera(nullptr);
		m_camera->deleteLater();
		m_camera = nullptr;
	}

	m_cameraIndex = index;
	m_camera = new QCamera(m_cameras[m_cameraIndex], this);
	m_session.setCamera(m_camera);
	emit stateChanged();
}

void QrScanner::startScanning()
{
	if (!m_camera) {
		m_statusText = tr("No camera available");
		emit stateChanged();
		return;
	}

	m_frameTimer.restart();
	m_camera->start();
	m_scanning = true;
	m_statusText = tr("Point camera at a QR code");
	emit stateChanged();
}

void QrScanner::stopScanning()
{
	if (m_camera)
		m_camera->stop();
	m_scanning = false;
	m_statusText = tr("Scanner paused");
	emit stateChanged();
}

void QrScanner::switchCamera()
{
	if (m_cameras.size() < 2)
		return;

	const bool wasScanning = m_scanning;
	openCamera((m_cameraIndex + 1) % m_cameras.size());
	if (wasScanning)
		startScanning();
}

void QrScanner::scanImageFile(const QUrl &fileUrl)
{
	const QString localPath = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();
	QImage image(localPath);
	if (image.isNull()) {
		m_statusText = tr("Could not open image file");
		emit stateChanged();
		return;
	}

	const QString previous = m_lastResult;
	decodeImage(image);
	if (m_lastResult == previous && m_lastResult.isEmpty()) {
		m_statusText = tr("No QR code found in image");
		emit stateChanged();
	}
}

void QrScanner::copyText(const QString &text)
{
	if (QClipboard *clipboard = QGuiApplication::clipboard()) {
		clipboard->setText(text);
		m_statusText = tr("Copied to clipboard");
		emit stateChanged();
	}
}

void QrScanner::clearResult()
{
	m_lastResult.clear();
	m_lastResultType.clear();
	emit resultChanged();

	if (m_camera && !m_scanning)
		startScanning();
}

void QrScanner::clearHistory()
{
	m_history.clear();
	emit historyChanged();
}

void QrScanner::onVideoFrameChanged(const QVideoFrame &frame)
{
	if (!m_scanning || !frame.isValid())
		return;

	if (m_frameTimer.isValid() && m_frameTimer.elapsed() < kDecodeIntervalMs)
		return;
	m_frameTimer.restart();

	QImage image = frame.toImage();
	if (!image.isNull())
		decodeImage(image);
}

void QrScanner::decodeImage(const QImage &image)
{
#ifdef HAVE_ZXING
	// Convert to 8-bit grayscale so ZXing can read it directly with minimal memory overhead.
	const QImage gray = image.convertToFormat(QImage::Format_Grayscale8);
	const ZXing::ImageView view(
		gray.constBits(),
		gray.width(),
		gray.height(),
		ZXing::ImageFormat::Lum,
		gray.bytesPerLine());

	ZXing::ReaderOptions options;
	options.setFormats(ZXing::BarcodeFormat::QRCode);
	options.setTryHarder(true);

	const ZXing::Result result = ZXing::ReadBarcode(view, options);
	if (result.isValid()) {
		const QString decoded = QString::fromStdString(result.text());
		if (!decoded.isEmpty())
			recordResult(decoded);
	}
#else
	Q_UNUSED(image)
	m_statusText = tr("Built without libzxing-dev; install zxing-cpp to decode QR codes.");
	emit stateChanged();
#endif
}

void QrScanner::recordResult(const QString &text)
{
	m_lastResult = text;
	m_lastResultType = classifyResult(text);
	m_statusText = tr("QR code detected!");

	// Pause the camera once a code is found so the user can read or act on it.
	if (m_camera && m_scanning) {
		m_camera->stop();
		m_scanning = false;
	}

	QVariantMap entry;
	entry[QStringLiteral("text")] = text;
	entry[QStringLiteral("type")] = m_lastResultType;
	entry[QStringLiteral("time")] = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
	m_history.prepend(entry);
	if (m_history.size() > 20)
		m_history.removeLast();

	emit resultChanged();
	emit historyChanged();
	emit stateChanged();
}

QString QrScanner::classifyResult(const QString &text)
{
	if (text.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
		|| text.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)) {
		return QStringLiteral("url");
	}
	if (text.startsWith(QStringLiteral("WIFI:"), Qt::CaseInsensitive)) {
		return QStringLiteral("wifi");
	}
	return QStringLiteral("text");
}
