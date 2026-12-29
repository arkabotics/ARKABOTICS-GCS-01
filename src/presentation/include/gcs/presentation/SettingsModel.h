#pragma once
#include <gcs/domain/Performance.h>

#include <QtCore/QObject>
#include <QtCore/QStringList>
#include <QtQml/qqmlregistration.h>

namespace gcs
{
struct SettingsView {
    PerformanceProfile draft{};
    PerformanceProfile active{};
    PerformanceProfile requested{};
    PerformanceProfile recommended{};
    Basis reason{};
    RenderingConfiguration choices;
    RenderingConfiguration effective;
    QString message;
    bool warning{};
    bool dirty{};
    bool canDiscard{};
    bool busy{};
    bool locked{};
    bool resetOnly{};
    bool restart{};
    bool softwareAllowed{};
};

// GUI-owned projection. Only committed values drive the shell.
class SettingsModel : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(SettingsModel)
    QML_UNCREATABLE("The composition root owns the settings model")
    Q_PROPERTY(QStringList systemInfo READ systemInfo CONSTANT FINAL)
    Q_PROPERTY(int mapProfile READ mapProfile NOTIFY stateChanged FINAL)
    Q_PROPERTY(int profile READ profile NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString activeName READ activeName NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString recommendedName READ recommendedName NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString explanation READ explanation NOTIFY stateChanged FINAL)
    Q_PROPERTY(QList<int> choices READ choices NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString message READ message NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool warning READ warning NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool dirty READ dirty NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canDiscard READ canDiscard NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool locked READ locked NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool resetOnly READ resetOnly NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool restart READ restart NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool softwareAllowed READ softwareAllowed NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool animations READ animations NOTIFY effectiveChanged FINAL)
    Q_PROPERTY(bool translucent READ translucent NOTIFY effectiveChanged FINAL)
    Q_PROPERTY(bool detailed READ detailed NOTIFY effectiveChanged FINAL)
    Q_PROPERTY(bool keepSetup READ keepSetup NOTIFY effectiveChanged FINAL)
    Q_PROPERTY(bool keepPreview READ keepPreview NOTIFY effectiveChanged FINAL)
    Q_PROPERTY(QStringList hardware READ hardware NOTIFY hardwareChanged FINAL)
public:
    [[nodiscard]] QStringList systemInfo() const;
    enum Option : quint8 {
        Motion,
        Effects,
        Overlay,
        BackendChoice,
        Power,
        Persistence,
        Preview,
        Workspace,
        Diagnostics
    };
    Q_ENUM(Option)

    [[nodiscard]] int mapProfile() const
    {
        if (view_.active == PerformanceProfile::Efficiency ||
            (view_.active == PerformanceProfile::Custom && view_.effective.powerSaving))
            return 0;
        return view_.active == PerformanceProfile::HighPerformance ? 2 : 1;
    }
    [[nodiscard]] int profile() const
    {
        return static_cast<int>(view_.draft);
    }
    [[nodiscard]] QString activeName() const;
    [[nodiscard]] QString recommendedName() const;
    [[nodiscard]] QString explanation() const;
    [[nodiscard]] QList<int> choices() const;
    [[nodiscard]] QString message() const
    {
        return view_.message;
    }
    [[nodiscard]] bool warning() const
    {
        return view_.warning;
    }
    [[nodiscard]] bool dirty() const
    {
        return view_.dirty;
    }
    [[nodiscard]] bool canDiscard() const
    {
        return view_.canDiscard;
    }
    [[nodiscard]] bool busy() const
    {
        return view_.busy;
    }
    [[nodiscard]] bool locked() const
    {
        return view_.locked;
    }
    [[nodiscard]] bool resetOnly() const
    {
        return view_.resetOnly;
    }
    [[nodiscard]] bool restart() const
    {
        return view_.restart;
    }
    [[nodiscard]] bool softwareAllowed() const
    {
        return view_.softwareAllowed;
    }
    [[nodiscard]] bool animations() const
    {
        return view_.effective.animations;
    }
    [[nodiscard]] bool translucent() const
    {
        return view_.effective.translucent;
    }
    [[nodiscard]] bool detailed() const
    {
        return view_.effective.detailed;
    }
    [[nodiscard]] bool keepSetup() const
    {
        return view_.effective.keepSetup;
    }
    [[nodiscard]] bool keepPreview() const
    {
        return view_.effective.keepPreview;
    }
    [[nodiscard]] QStringList hardware() const
    {
        return hardware_;
    }
    void publish(SettingsView next);
    void publishHardware(const HardwareCapabilities& data);

signals:
    void profileRequested(int index);
    void optionRequested(int option, int value);
    void applyRequested();
    void discardRequested();
    void defaultsRequested();
    void monitoringRequested(bool visible);
    void refreshRequested();

    void stateChanged();
    void hardwareChanged();
    void effectiveChanged();

private:
    SettingsView view_;
    QStringList hardware_;
};
} // namespace gcs
