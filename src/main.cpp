#include <QGuiApplication>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlEngine>
#include <QTranslator>

#include "qrscanner.h"

int main(int argc, char *argv[])
{
	QGuiApplication app(argc, argv);
	app.setApplicationName(QStringLiteral("cutie-qrscanner"));
	app.setOrganizationName(QStringLiteral("Cutie"));

	QTranslator translator;
	(void)translator.load(QStringLiteral(":/i18n/cutie-qrscanner_") + QLocale::system().name());
	app.installTranslator(&translator);

	qmlRegisterSingletonType<QrScanner>(
		"Cutie.QrScanner", 1, 0, "QrScanner",
		[](QQmlEngine *, QJSEngine *) -> QObject * { return new QrScanner(); });

	QQmlApplicationEngine engine;
	const QUrl url(QStringLiteral("qrc:/main.qml"));
	QObject::connect(
		&engine, &QQmlApplicationEngine::objectCreated, &app,
		[url](QObject *obj, const QUrl &objUrl) {
			if (!obj && url == objUrl)
				QCoreApplication::exit(-1);
		},
		Qt::QueuedConnection);
	engine.load(url);

	return app.exec();
}
