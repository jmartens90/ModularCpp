// main.cpp: start de app en laadt de QML-gebruikersinterface.
// De main blijft bewust leeg: alle logica komt in klassen (namespace synth).

#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("ModularSynth", "Main");

    return app.exec();
}
