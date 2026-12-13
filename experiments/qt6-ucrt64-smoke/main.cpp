#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <cstring>

int main(int argc, char *argv[]) {
    bool smoke_test = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-test") == 0) {
            smoke_test = true;
            break;
        }
    }

    if (smoke_test) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
        qputenv("QT_QUICK_BACKEND", "software");
    }

    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    engine.loadFromModule("Qt6Ucrt64Smoke", "Main");

    if (engine.rootObjects().isEmpty()) {
        return 2;
    }

    if (smoke_test) {
        return 0;
    }

    return app.exec();
}
