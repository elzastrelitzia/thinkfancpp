#include <QApplication>
#include <QMainWindow>
#include <QLabel>
#include <QRadioButton>
#include <QSlider>
#include <QPushButton>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QImageReader>
#include <QPixmap>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QButtonGroup>
#include <QCloseEvent>

#include "gui/FanBackend.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    using QMainWindow::QMainWindow;
protected:
    void closeEvent(QCloseEvent* event) override {
        if (!QSystemTrayIcon::isSystemTrayAvailable()) {
            event->accept();
            QApplication::quit();
            return;
        }
        event->ignore();
        hide();
    }
};

// Decode the PNG directly at 256x256 (~262 KB) instead of loading the full
// 1280x1280 image (~6.5 MB) and scaling down afterwards. Cuts the icon
// startup peak from ~13 MB (two icons) to ~0.5 MB.
static QIcon scaledIcon(const QString& path) {
    QImageReader reader(path);
    reader.setScaledSize(QSize(256, 256));
    return QIcon(QPixmap::fromImage(reader.read()));
}

int main(int argc, char* argv[]) {
    Q_INIT_RESOURCE(thinkfancpp);
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("thinkfancpp"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    thinkfan::FanBackend backend;

    MainWindow window;
    window.setWindowTitle(QStringLiteral("thinkfancpp"));
    window.setWindowIcon(scaledIcon(backend.darkMode()
        ? QStringLiteral(":/icons/logo-sizes/logoDark_1280x1280.png")
        : QStringLiteral(":/icons/logo-sizes/logoLight_1280x1280.png")));

    QWidget* central = new QWidget();
    QGridLayout* layout = new QGridLayout(central);

    QLabel* cpuTempLabel = new QLabel(backend.cpuTemp());
    QLabel* fanRpmLabel = new QLabel(backend.fanRpm());
    QLabel* fanLevelLabel = new QLabel(backend.fanLevel());
    QLabel* fanEnabledLabel =
        new QLabel(backend.readable() ? (backend.fanEnabled() ? QStringLiteral("Enabled")
                                                          : QStringLiteral("Disabled"))
                                      : QStringLiteral("Unavailable"));
    QLabel* statusLabel = new QLabel(backend.statusText());

    layout->addWidget(new QLabel(QStringLiteral("CPU Temperature:")), 0, 0);
    layout->addWidget(cpuTempLabel, 0, 1);
    layout->addWidget(new QLabel(QStringLiteral("Fan RPM:")), 1, 0);
    layout->addWidget(fanRpmLabel, 1, 1);
    layout->addWidget(new QLabel(QStringLiteral("Fan Level:")), 2, 0);
    layout->addWidget(fanLevelLabel, 2, 1);
    layout->addWidget(new QLabel(QStringLiteral("Fan Control:")), 3, 0);
    layout->addWidget(fanEnabledLabel, 3, 1);
    layout->addWidget(new QLabel(QStringLiteral("Status:")), 4, 0);
    layout->addWidget(statusLabel, 4, 1);

    auto refreshLabels = [&]() {
        cpuTempLabel->setText(backend.cpuTemp());
        fanRpmLabel->setText(backend.fanRpm());
        fanLevelLabel->setText(backend.fanLevel());
        fanEnabledLabel->setText(
            backend.readable() ? (backend.fanEnabled() ? QStringLiteral("Enabled")
                                                           : QStringLiteral("Disabled"))
                               : QStringLiteral("Unavailable"));
        statusLabel->setText(backend.statusText());
    };

    QObject::connect(&backend, &thinkfan::FanBackend::cpuTempChanged, refreshLabels);
    QObject::connect(&backend, &thinkfan::FanBackend::fanRpmChanged, refreshLabels);
    QObject::connect(&backend, &thinkfan::FanBackend::fanLevelChanged, refreshLabels);
    QObject::connect(&backend, &thinkfan::FanBackend::fanEnabledChanged, refreshLabels);
    QObject::connect(&backend, &thinkfan::FanBackend::statusTextChanged, refreshLabels);
    QObject::connect(&backend, &thinkfan::FanBackend::thinkfanWarningChanged, [&]() {
        statusLabel->setText(backend.thinkfanWarning().isEmpty()
                                 ? QString()
                                 : backend.thinkfanWarning());
    });

    QLabel* modeLabel = new QLabel(QStringLiteral("Fan Mode"));
    modeLabel->setStyleSheet(QStringLiteral("font-weight: bold;"));

    QButtonGroup* modeGroup = new QButtonGroup(&window);
    QRadioButton* autoRadio = new QRadioButton(QStringLiteral("Auto"));
    QRadioButton* manualRadio = new QRadioButton(QStringLiteral("Manual"));
    autoRadio->setChecked(backend.fanMode() == QStringLiteral("auto"));
    manualRadio->setChecked(backend.fanMode() == QStringLiteral("manual"));
    modeGroup->addButton(autoRadio);
    modeGroup->addButton(manualRadio);
    modeGroup->setExclusive(false);

    QObject::connect(autoRadio, &QRadioButton::toggled, [&](bool checked) {
        if (checked) {
            backend.setAuto();
        } else if (backend.fanMode() == QStringLiteral("auto")) {
            autoRadio->blockSignals(true);
            autoRadio->setChecked(true);
            autoRadio->blockSignals(false);
        }
    });
    QObject::connect(manualRadio, &QRadioButton::toggled, [&](bool checked) {
        if (checked) backend.setManual(backend.manualValue());
    });
    QObject::connect(&backend, &thinkfan::FanBackend::fanModeChanged, [&]() {
        const QString mode = backend.fanMode();
        autoRadio->setChecked(mode == QStringLiteral("auto"));
        manualRadio->setChecked(mode == QStringLiteral("manual"));
    });

    QSlider* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 7);
    slider->setValue(backend.manualValue());
    slider->setEnabled(manualRadio->isChecked());
    QObject::connect(slider, &QSlider::valueChanged, [&](int value) {
        backend.setManualValue(value);
        backend.setManual(value);
    });
    QObject::connect(manualRadio, &QRadioButton::toggled, slider, &QSlider::setEnabled);
    QObject::connect(&backend, &thinkfan::FanBackend::manualValueChanged, [&]() {
        slider->setValue(backend.manualValue());
    });

    QPushButton* fullSpeedBtn = new QPushButton(QStringLiteral("Full-speed"));
    QPushButton* disengageBtn = new QPushButton(QStringLiteral("Disengaged"));

    QObject::connect(fullSpeedBtn, &QPushButton::clicked, [&]() {
        autoRadio->setChecked(false);
        manualRadio->setChecked(false);
        backend.setFullSpeed();
    });
    QObject::connect(disengageBtn, &QPushButton::clicked, [&]() {
        autoRadio->setChecked(false);
        manualRadio->setChecked(false);
        backend.setDisengaged();
    });

    QObject::connect(&backend, &thinkfan::FanBackend::fanModeChanged, [&]() {
        const QString mode = backend.fanMode();
        fullSpeedBtn->setProperty("active", mode == QStringLiteral("full-speed"));
        disengageBtn->setProperty("active", mode == QStringLiteral("disengaged"));
    });

    QWidget* modeWidget = new QWidget();
    QHBoxLayout* modeLayout = new QHBoxLayout(modeWidget);
    modeLayout->addWidget(autoRadio);
    modeLayout->addWidget(manualRadio);
    modeLayout->addStretch();

    QWidget* buttonWidget = new QWidget();
    QHBoxLayout* buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->addWidget(fullSpeedBtn);
    buttonLayout->addWidget(disengageBtn);
    buttonLayout->addStretch();

    layout->addWidget(modeLabel, 5, 0, 1, 2);
    layout->addWidget(modeWidget, 6, 0, 1, 2);
    layout->addWidget(slider, 7, 0, 1, 2);
    layout->addWidget(buttonWidget, 8, 0, 1, 2);

    window.setCentralWidget(central);

    auto applyTheme = [&](bool dark) {
        QPalette pal = app.palette();
        if (dark) {
            pal.setColor(QPalette::Window, QColor("#1e1f22"));
            pal.setColor(QPalette::WindowText, QColor("#e6e6e6"));
            pal.setColor(QPalette::Base, QColor("#2b2d31"));
            pal.setColor(QPalette::Text, QColor("#e6e6e6"));
            pal.setColor(QPalette::Button, QColor("#2b2d31"));
            pal.setColor(QPalette::ButtonText, QColor("#e6e6e6"));
            app.setPalette(pal);
            window.setPalette(pal);
            central->setPalette(pal);
        } else {
            pal.setColor(QPalette::Window, QColor("#f5f5f5"));
            pal.setColor(QPalette::WindowText, QColor("#1f1f1f"));
            pal.setColor(QPalette::Base, QColor("#ffffff"));
            pal.setColor(QPalette::Text, QColor("#1f1f1f"));
            pal.setColor(QPalette::Button, QColor("#f0f0f0"));
            pal.setColor(QPalette::ButtonText, QColor("#1f1f1f"));
            app.setPalette(pal);
            window.setPalette(pal);
            central->setPalette(pal);
        }
        const QString txt = dark ? QStringLiteral("#e6e6e6") : QStringLiteral("#1f1f1f");
        cpuTempLabel->setStyleSheet(QString("QLabel { color: %1; }").arg(txt));
        fanRpmLabel->setStyleSheet(QString("QLabel { color: %1; }").arg(txt));
        fanLevelLabel->setStyleSheet(QString("QLabel { color: %1; }").arg(txt));
        fanEnabledLabel->setStyleSheet(QString("QLabel { color: %1; }").arg(txt));
        statusLabel->setStyleSheet(QString("QLabel { color: %1; }").arg(txt));
        modeLabel->setStyleSheet(QString("QLabel { color: %1; font-weight: bold; }").arg(txt));
        autoRadio->setStyleSheet(QString("QRadioButton { color: %1; }").arg(txt));
        manualRadio->setStyleSheet(QString("QRadioButton { color: %1; }").arg(txt));
    };

    QObject::connect(&backend, &thinkfan::FanBackend::darkModeChanged,
                     [&]() {
                         applyTheme(backend.darkMode());
                         window.setWindowIcon(scaledIcon(backend.darkMode()
                             ? QStringLiteral(":/icons/logo-sizes/logoDark_1280x1280.png")
                             : QStringLiteral(":/icons/logo-sizes/logoLight_1280x1280.png")));
                     });
    applyTheme(backend.darkMode());

    QSystemTrayIcon* tray = nullptr;
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        app.setQuitOnLastWindowClosed(false);
        auto updateTrayIcon = [&tray, &backend]() {
            tray->setIcon(scaledIcon(backend.darkMode()
                ? QStringLiteral(":/icons/logo-sizes/logoDark_1280x1280.png")
                : QStringLiteral(":/icons/logo-sizes/logoLight_1280x1280.png")));
        };
        tray = new QSystemTrayIcon(scaledIcon(backend.darkMode()
            ? QStringLiteral(":/icons/logo-sizes/logoDark_1280x1280.png")
            : QStringLiteral(":/icons/logo-sizes/logoLight_1280x1280.png")),
                                   &window);
        QMenu* trayMenu = new QMenu();
        QAction* showAction = trayMenu->addAction(QStringLiteral("Show"));
        QObject::connect(showAction, &QAction::triggered, &window, &QMainWindow::show);
        QAction* autoTrayAction = trayMenu->addAction(QStringLiteral("Auto"));
        QObject::connect(autoTrayAction, &QAction::triggered, &backend,
                         &thinkfan::FanBackend::setAuto);
        QAction* fullTrayAction = trayMenu->addAction(QStringLiteral("Full-speed"));
        QObject::connect(fullTrayAction, &QAction::triggered, &backend,
                         &thinkfan::FanBackend::setFullSpeed);
        trayMenu->addSeparator();
        QAction* quitTrayAction = trayMenu->addAction(QStringLiteral("Quit"));
        QObject::connect(quitTrayAction, &QAction::triggered, &app, &QApplication::quit);
        tray->setContextMenu(trayMenu);
        tray->show();
        QObject::connect(tray, &QSystemTrayIcon::activated, &window,
                         [&window](QSystemTrayIcon::ActivationReason reason) {
                             if (reason == QSystemTrayIcon::Trigger) {
                                 window.show();
                             }
                         });

        auto updateTrayToolTip = [&tray, &backend]() {
            tray->setToolTip(QStringLiteral("thinkfancpp: %1 • %2").arg(backend.cpuTemp(), backend.fanRpm()));
        };
        updateTrayToolTip();
        QObject::connect(&backend, &thinkfan::FanBackend::cpuTempChanged,
                         [&tray, &backend]() {
                             tray->setToolTip(
                                 QStringLiteral("thinkfancpp: %1 • %2")
                                     .arg(backend.cpuTemp(), backend.fanRpm()));
                         });
        QObject::connect(&backend, &thinkfan::FanBackend::fanRpmChanged,
                         [&tray, &backend]() {
                             tray->setToolTip(
                                 QStringLiteral("%1 • %2")
                                     .arg(backend.cpuTemp(), backend.fanRpm()));
                         });
        QObject::connect(&backend, &thinkfan::FanBackend::darkModeChanged, updateTrayIcon);
    }

    window.show();

    return app.exec();
}

#include "main.moc"
