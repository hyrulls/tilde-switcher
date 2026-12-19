// SPDX-License-Identifier: GPL-3.0-or-later
// Switcher Engine + Transition Engine (white paper 4.4 modules 7 & 8).
// Pure state machine: no video here. The Compositor reads snapshot() every frame.
#pragma once

#include <QColor>
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <array>

namespace vas {

struct SwitcherSnapshot {
    int program = 6;
    int preview = 0;
    double position = 0.0; // 0..1 progress of the running transition
    QString type = QStringLiteral("mix");
    QString wipe = QStringLiteral("h");
    QColor dipColor = QColor(0xff, 0x3b, 0x30);
    double ftb = 0.0; // 0..1 fade-to-black level

    // Upstream keyer (chroma / luma)
    double uskAlpha = 0.0;
    QString uskMode = QStringLiteral("chroma");
    int uskFill = 4;
    QString uskKeyColor = QStringLiteral("green");
    int uskThreshold = 40;
    int uskSoftness = 40;
    bool uskSpill = true;

    // Picture-in-picture
    double pipAlpha = 0.0;
    int pipSource = 3;
    QString pipCorner = QStringLiteral("br");
    int pipSize = 30;

    // Downstream keyers
    double dsk1Alpha = 0.0;
    double dsk2Alpha = 0.0;
    double dsk2Progress = 0.0;
    QString ltName;
    QString ltTitle;
    QImage logo;
    QString liveLabel = QStringLiteral("LANGSUNG");
    QString stingerLabel = QStringLiteral("VIRTUAL ATEM STUDIO");

    // SuperSource
    QString ssrcLayout = QStringLiteral("2x2");
    std::array<int, 6> ssrcBoxes{0, 1, 2, 3, 4, 5};
    bool ssrcLabels = true;
    bool ssrcHighlight = true;
    int talkingMask = 0; // bit per source: someone linked to it is speaking
};

class SwitcherEngine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int program READ program NOTIFY programChanged)
    Q_PROPERTY(int preview READ preview WRITE setPreview NOTIFY previewChanged)
    Q_PROPERTY(QString transitionType READ transitionType WRITE setTransitionType NOTIFY transitionSettingsChanged)
    Q_PROPERTY(int durationMs READ durationMs WRITE setDurationMs NOTIFY transitionSettingsChanged)
    Q_PROPERTY(QString wipePattern READ wipePattern WRITE setWipePattern NOTIFY transitionSettingsChanged)
    Q_PROPERTY(QColor dipColor READ dipColor WRITE setDipColor NOTIFY transitionSettingsChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(bool inTransition READ inTransition NOTIFY positionChanged)
    Q_PROPERTY(double tbarValue READ tbarValue NOTIFY positionChanged)
    Q_PROPERTY(bool ftbActive READ ftbActive NOTIFY ftbChanged)
    Q_PROPERTY(double ftbLevel READ ftbLevel NOTIFY ftbChanged)
    Q_PROPERTY(int ftbRateMs READ ftbRateMs WRITE setFtbRateMs NOTIFY ftbChanged)
    Q_PROPERTY(int cameraCount READ cameraCount NOTIFY cameraCountChanged)

    Q_PROPERTY(bool uskOnAir READ uskOnAir WRITE setUskOnAir NOTIFY keyersChanged)
    Q_PROPERTY(QString uskMode READ uskMode WRITE setUskMode NOTIFY keyersChanged)
    Q_PROPERTY(int uskFill READ uskFill WRITE setUskFill NOTIFY keyersChanged)
    Q_PROPERTY(QString uskKeyColor READ uskKeyColor WRITE setUskKeyColor NOTIFY keyersChanged)
    Q_PROPERTY(int uskThreshold READ uskThreshold WRITE setUskThreshold NOTIFY keyersChanged)
    Q_PROPERTY(int uskSoftness READ uskSoftness WRITE setUskSoftness NOTIFY keyersChanged)
    Q_PROPERTY(bool uskSpill READ uskSpill WRITE setUskSpill NOTIFY keyersChanged)
    Q_PROPERTY(bool pipOnAir READ pipOnAir WRITE setPipOnAir NOTIFY keyersChanged)
    Q_PROPERTY(int pipSource READ pipSource WRITE setPipSource NOTIFY keyersChanged)
    Q_PROPERTY(QString pipCorner READ pipCorner WRITE setPipCorner NOTIFY keyersChanged)
    Q_PROPERTY(int pipSize READ pipSize WRITE setPipSize NOTIFY keyersChanged)
    Q_PROPERTY(bool dsk1OnAir READ dsk1OnAir WRITE setDsk1OnAir NOTIFY keyersChanged)
    Q_PROPERTY(bool dsk2OnAir READ dsk2OnAir WRITE setDsk2OnAir NOTIFY keyersChanged)
    Q_PROPERTY(QString lowerThirdName READ lowerThirdName WRITE setLowerThirdName NOTIFY keyersChanged)
    Q_PROPERTY(QString lowerThirdTitle READ lowerThirdTitle WRITE setLowerThirdTitle NOTIFY keyersChanged)
    Q_PROPERTY(bool customLogo READ customLogo NOTIFY keyersChanged)

    Q_PROPERTY(QString ssrcLayout READ ssrcLayout WRITE setSsrcLayout NOTIFY superSourceChanged)
    Q_PROPERTY(QVariantList ssrcBoxes READ ssrcBoxes NOTIFY superSourceChanged)
    Q_PROPERTY(int ssrcBoxCount READ ssrcBoxCount NOTIFY superSourceChanged)
    Q_PROPERTY(bool ssrcLabels READ ssrcLabels WRITE setSsrcLabels NOTIFY superSourceChanged)
    Q_PROPERTY(bool ssrcHighlight READ ssrcHighlight WRITE setSsrcHighlight NOTIFY superSourceChanged)
    Q_PROPERTY(int talkingMask READ talkingMask NOTIFY talkingChanged)

public:
    explicit SwitcherEngine(QObject *parent = nullptr);

    // --- operator actions -------------------------------------------------
    Q_INVOKABLE void cut();                    // instant Preview -> Program
    Q_INVOKABLE void autoTransition();         // run selected transition
    Q_INVOKABLE void setTbar(double value);    // manual transition, 0..1
    Q_INVOKABLE bool hotCut(int source);       // Program bus: straight to air
    Q_INVOKABLE void swap();                   // exchange without transition
    Q_INVOKABLE void toggleFtb();
    Q_INVOKABLE bool isAvailable(int source) const;
    Q_INVOKABLE bool loadLogo(const QString &localFile);
    Q_INVOKABLE void setSsrcBox(int box, int source); // source -1 = empty box
    static int boxCountForLayout(const QString &layout);
    Q_INVOKABLE void resetLogo();

    // Advances transitions and keyer fades. Called ~60x per second.
    void tick(qint64 nowMs);
    SwitcherSnapshot snapshot() const;
    void setCameraCount(int n);
    void setLabels(const QString &live, const QString &stinger);

    int program() const { return m_program; }
    int preview() const { return m_preview; }
    void setPreview(int source);
    QString transitionType() const { return m_type; }
    void setTransitionType(const QString &t);
    int durationMs() const { return m_durationMs; }
    void setDurationMs(int ms);
    QString wipePattern() const { return m_wipe; }
    void setWipePattern(const QString &w);
    QColor dipColor() const { return m_dip; }
    void setDipColor(const QColor &c);
    double position() const { return m_position; }
    bool inTransition() const { return m_position > 0.0; }
    double tbarValue() const { return m_tbarValue; }
    bool ftbActive() const { return m_ftbOn; }
    double ftbLevel() const { return m_ftb; }
    int ftbRateMs() const { return m_ftbRateMs; }
    void setFtbRateMs(int ms);
    int cameraCount() const { return m_cameraCount; }

    bool uskOnAir() const { return m_uskOn; }
    void setUskOnAir(bool v);
    QString uskMode() const { return m_uskMode; }
    void setUskMode(const QString &v);
    int uskFill() const { return m_uskFill; }
    void setUskFill(int v);
    QString uskKeyColor() const { return m_uskKeyColor; }
    void setUskKeyColor(const QString &v);
    int uskThreshold() const { return m_uskThreshold; }
    void setUskThreshold(int v);
    int uskSoftness() const { return m_uskSoftness; }
    void setUskSoftness(int v);
    bool uskSpill() const { return m_uskSpill; }
    void setUskSpill(bool v);
    bool pipOnAir() const { return m_pipOn; }
    void setPipOnAir(bool v);
    int pipSource() const { return m_pipSource; }
    void setPipSource(int v);
    QString pipCorner() const { return m_pipCorner; }
    void setPipCorner(const QString &v);
    int pipSize() const { return m_pipSize; }
    void setPipSize(int v);
    bool dsk1OnAir() const { return m_dsk1On; }
    void setDsk1OnAir(bool v);
    bool dsk2OnAir() const { return m_dsk2On; }
    void setDsk2OnAir(bool v);
    QString lowerThirdName() const { return m_ltName; }
    void setLowerThirdName(const QString &v);
    QString lowerThirdTitle() const { return m_ltTitle; }
    void setLowerThirdTitle(const QString &v);
    bool customLogo() const { return !m_logo.isNull(); }

    QString ssrcLayout() const { return m_ssrcLayout; }
    void setSsrcLayout(const QString &v);
    QVariantList ssrcBoxes() const;
    void setSsrcBoxes(const QVariantList &boxes);
    int ssrcBoxCount() const { return boxCountForLayout(m_ssrcLayout); }
    bool ssrcLabels() const { return m_ssrcLabels; }
    void setSsrcLabels(bool v);
    bool ssrcHighlight() const { return m_ssrcHighlight; }
    void setSsrcHighlight(bool v);
    int talkingMask() const { return m_talking; }
    void setTalkingMask(int mask);

signals:
    void programChanged();
    void previewChanged();
    void transitionSettingsChanged();
    void positionChanged();
    void ftbChanged();
    void keyersChanged();
    void cameraCountChanged();
    void transitionCompleted(int newProgram);
    void rejected(int source); // source not available in the current profile
    void superSourceChanged();
    void talkingChanged();

private:
    void finishTransition();
    void setPosition(double p, double tbar);

    mutable QMutex m_mx;
    int m_program = 6;
    int m_preview = 0;
    QString m_type = QStringLiteral("mix");
    int m_durationMs = 1000;
    QString m_wipe = QStringLiteral("h");
    QColor m_dip = QColor(0xff, 0x3b, 0x30);
    double m_position = 0.0;
    double m_tbarValue = 0.0;
    double m_tbarOrigin = 0.0;
    bool m_auto = false;
    qint64 m_autoStart = 0;
    qint64 m_lastTick = -1;
    qint64 m_now = 0;
    bool m_ftbOn = false;
    double m_ftb = 0.0;
    int m_ftbRateMs = 1000;
    int m_cameraCount = 6;

    bool m_uskOn = false, m_pipOn = false, m_dsk1On = false, m_dsk2On = false;
    double m_uskA = 0, m_pipA = 0, m_dsk1A = 0, m_dsk2A = 0, m_dsk2P = 0;
    QString m_uskMode = QStringLiteral("chroma");
    int m_uskFill = 4;
    QString m_uskKeyColor = QStringLiteral("green");
    int m_uskThreshold = 40, m_uskSoftness = 40;
    bool m_uskSpill = true;
    int m_pipSource = 3;
    QString m_pipCorner = QStringLiteral("br");
    int m_pipSize = 30;
    QString m_ltName = QStringLiteral("Dr. Aisyah Rahman");
    QString m_ltTitle = QStringLiteral("Ketua Pegawai Digital");
    QImage m_logo;
    QString m_liveLabel = QStringLiteral("LANGSUNG");
    QString m_stingerLabel = QStringLiteral("VIRTUAL ATEM STUDIO");
    QString m_ssrcLayout = QStringLiteral("2x2");
    std::array<int, 6> m_ssrcBoxes{0, 1, 2, 3, 4, 5};
    bool m_ssrcLabels = true;
    bool m_ssrcHighlight = true;
    int m_talking = 0;
};

} // namespace vas
