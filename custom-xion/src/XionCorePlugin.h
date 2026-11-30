#pragma once

#include "QGCCorePlugin.h"
#include "QGCOptions.h"

class XionCorePlugin;

Q_DECLARE_LOGGING_CATEGORY(XionLog)

class XionOptions;

class XionFlyViewOptions : public QGCFlyViewOptions
{
public:
    explicit XionFlyViewOptions(XionOptions *options, QObject *parent = nullptr);

protected:
    // ECM status box bottom left, so the map/video picture-in-picture moves to the right
    bool pipOnRight() const final { return true; }
    QUrl overlayUrl() const final { return QUrl(QStringLiteral("qrc:/xion/qml/XionFlyOverlay.qml")); }
    QUrl videoOverlayUrl() const final { return QUrl(QStringLiteral("qrc:/xion/qml/XionVideoOverlay.qml")); }
};

class XionOptions : public QGCOptions
{
public:
    explicit XionOptions(XionCorePlugin *plugin, QObject *parent = nullptr);
    ~XionOptions();

    const QGCFlyViewOptions *flyViewOptions() const final { return _flyViewOptions; }

    // Application Settings > Avix Gimbal
    bool showAvixGimbalSettings() const final { return true; }
    // Application Settings > ECM Setup
    bool showEcmSetupSettings() const final { return true; }

    // Otherwise stock QGC options for now. Product restrictions (hidden pages,
    // single vehicle, ...) go here as overrides — see AculaOptions for examples.

private:
    XionFlyViewOptions *_flyViewOptions = nullptr;
};

class XionCorePlugin : public QGCCorePlugin
{
    Q_OBJECT
public:
    explicit XionCorePlugin(QObject *parent = nullptr);
    ~XionCorePlugin();

    static QGCCorePlugin *instance();

    QGCOptions *options() final;

    // Indoor = dark palette, outdoor = light palette
    QString brandImageIndoor()  const final { return QStringLiteral("/brand/ToolbarLogoDark.png"); }
    QString brandImageOutdoor() const final { return QStringLiteral("/brand/ToolbarLogoLight.png"); }

    /// Xion Control palette: black / grey / green, orange as a sparing accent.
    void paletteOverride(const QString &colorName, QGCPalette::PaletteColorInfo_t &colorInfo) final;

    /// Registers the XionControl QML module (XionEcm, XionGimbal singletons) and starts both controllers
    QQmlApplicationEngine *createQmlApplicationEngine(QObject *parent) final;

private:
    XionOptions *_options = nullptr;
};
