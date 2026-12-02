#ifndef HOSTSCANTAB_H
#define HOSTSCANTAB_H

#include <QPointer>
#include <QWidget>
#include <QHash>
#include <QList>
#include <QSet>
#include <QStringList>

#include "bmcnames.h"
#include "sshconnection.h"

QT_BEGIN_NAMESPACE
class QBoxLayout;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QNetworkAddressEntry;
class QProcess;
class QProgressBar;
class QPushButton;
class QSpinBox;
class PortComboBox;
class QThread;
class QTreeWidget;
class QTreeWidgetItem;
QT_END_NAMESPACE

class SftpWorker;

// A tab beside the terminals (like mRemoteNG's Port Scan) that finds hosts with SSH open in an IPv4 range, from this computer or through
// a saved SSH connection, and imports them as new connections. Both run the
// same shell script (ping sweep, TCP check of the SSH port, then the ARP
// table for MAC addresses); it needs only standard Linux tools.
class HostScanTab : public QWidget
{
    Q_OBJECT

public:
    HostScanTab(const QList<SSHConnection> &connections, const QStringList &folders,
                   QWidget *parent = nullptr);
    ~HostScanTab() override;

    // Preselect where to scan from (an index into connections, or -1 for
    // this computer) and which folder to import into
    void setScanFrom(int connectionIndex);
    void setImportFolder(const QString &folder);
    // Keeps "Scan from" and the saved-host marks in step with the connection list
    void setConnections(const QList<SSHConnection> &connections, const QStringList &folders);
    bool isScanning() const { return m_scanning; }

    // The import options can sit in the window's side panel while this tab is
    // shown, so the panel's space isn't left empty (laid out top to bottom there)
    void lendImportSection(QWidget *container);
    void takeBackImportSection();

    // Builds the scan script; public so it can be tested on its own
    static QString scanScript(quint32 start, quint32 end, int port, int timeoutSeconds,
                              bool findBmcs = false);
    static QString redfishSummary(const QByteArray &serviceRoot);
    // Local ports for one forward per BMC: from `first` up, skipping the ports
    // in `taken` and any that canBind says this PC can't open
    static QList<int> pickLocalPorts(int count, int first, const QSet<int> &taken,
                                     bool (*canBind)(int port));
    static bool parseIPv4(const QString &text, quint32 *address);
    static QString formatIPv4(quint32 address);
    // A result cell as it is copied: the IP without its "(saved)" mark
    static QString cellText(const QTreeWidgetItem *row, int column);

    // Copies the selected results (Ctrl+C, or Edit > Copy while this tab is shown)
    void copySelection();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    // The new connections to save; hosts that already have one are left out
    void importConnections(const QList<SSHConnection> &connections);
    // Port forwards to add to the saved connection the scan ran through
    // (found by folder and name); connectNow opens its SSH tab to start them
    void addTunnels(const SSHConnection &via, const QList<SSHTunnel> &tunnels, bool connectNow);
    // BMC actions > Serial console on a result row: run on via, or here
    void openBmcConsole(const SSHConnection &via, bool throughVia, const QString &host, const QString &name);

private slots:
    void onScanFromChanged();
    void startScan();
    void stopScan();
    void importChecked();
    void updateImportButton();
    void forwardBmcs();
    void showResultsMenu(const QPoint &pos);

private:
    void setDefaultRange();
    void followStartAddress(const QString &text);
    static bool localScanAddress(QNetworkAddressEntry *result);
    void handleOutput(const QByteArray &data);
    void handleLine(const QString &line);
    // What the port check found for one host
    enum PortState { NotChecked, Open, Refused, TimedOut, Unreachable, Closed };

    void finishScan(const QString &error);
    void scriptEnded(int exitCode, bool crashed);
    QString stderrTail() const;
    QTreeWidgetItem *rowFor(quint32 address);
    QList<QTreeWidgetItem *> copyRows(QTreeWidgetItem *clicked) const;
    // One line per row: that column, or the shown columns tab-separated (column -1)
    QString copyText(const QList<QTreeWidgetItem *> &rows, int column) const;
    static void copyToClipboard(const QString &text);
    void setRowSsh(QTreeWidgetItem *row, PortState state);
    void setRowBmc(quint32 address);
    // The name to show for a host: the BMC's own when it gave one, else DNS
    QString displayName(quint32 address) const;
    // Asks the BMCs at addresses for their hostnames, with their saved
    // logins. AskSelected asks once for a login for those without one (or
    // whose login was refused); AskAfterScan does the same at the end of a
    // scan, unless that was turned off with "Don't ask after scans".
    // AskRefusedAfterScan: the second round after a scan, for BMCs whose
    // saved login was refused
    enum LoginPrompt { NoPrompt, AskSelected, AskAfterScan, AskRefusedAfterScan };
    QString namesSummary() const;
    int nameRepeats(quint32 address) const;
    int serverNameRepeats(const QString &name) const;
    void readBmcNames(const QList<quint32> &addresses, LoginPrompt prompt);
    static bool asksLoginAfterScan();
    static void setAsksLoginAfterScan(bool ask);
    void updateForwardButton();
    void showStatus(const QString &text, bool isError = false);
    void setScanning(bool scanning);
    void stopRemoteWorker();
    const SSHConnection *scanFromConnection() const;
    const SSHConnection *scannedThrough() const;

    QList<SSHConnection> m_connections;
    QSet<QString> m_savedHosts;

    QLineEdit *m_startEdit;
    QLineEdit *m_endEdit;
    PortComboBox *m_portCombo;
    QSpinBox *m_timeoutSpin;
    QCheckBox *m_bmcCheck;
    QComboBox *m_scanFromCombo;
    QLabel *m_scanFromNote;
    QPushButton *m_scanButton;
    QPushButton *m_stopButton;
    QProgressBar *m_progress;
    QLabel *m_statusLabel;
    QPushButton *m_forwardButton;
    QTreeWidget *m_results;
    QComboBox *m_folderCombo;
    QLineEdit *m_usernameEdit;
    QPushButton *m_importButton;
    QPointer<QWidget> m_importGroup;
    QBoxLayout *m_importRow;
    QBoxLayout *m_layout;
    bool m_rangeEdited;
    bool m_endEdited;         // The user typed an end address: stop following the start

    // Scan in progress
    QProcess *m_process;
    QThread *m_workerThread;
    SftpWorker *m_worker;
    bool m_scanning;
    bool m_stopRequested;
    QByteArray m_pending;      // Output after the last full line
    enum Section { Probes, Arp, Self } m_section;
    quint32 m_rangeStart;
    quint32 m_rangeEnd;
    int m_scanPort;
    int m_done;
    bool m_noPortCheck;
    bool m_sawEnd;            // The script printed END: it ran to the end
    bool m_commandStarted;    // A remote scan logged in and started the script
    QString m_scanFromName;   // "this computer" or the connection, for messages
    QByteArray m_stderr;      // Last part of the script's error output
    bool m_noPing;
    QHash<quint32, QTreeWidgetItem *> m_rows;
    QHash<quint32, PortState> m_ports;
    QHash<quint32, QString> m_macs;
    // Looking for BMCs (port 443, then Redfish)
    bool m_findBmcs;
    bool m_noCurl;
    QString m_scanFromKey;            // Folder and name of the connection the last scan ran through
    QSet<quint32> m_web;              // Port 443 open
    QHash<quint32, QString> m_redfish;  // Answered Redfish: vendor and product
    QHash<quint32, QString> m_names;  // From /etc/hosts or DNS on the scanning host
    QHash<quint32, QString> m_power;  // BMC power state from the last power command
    QHash<quint32, BmcNames::Names> m_bmcNames;  // What the BMC itself said (Redfish, logged in)
    QHash<quint32, QString> m_bmcNameUser;       // The BMC login that read them
    QSet<quint32> m_namesReading;                // Being asked now
    QPointer<BmcNames::Reader> m_nameReader;
    QString m_scanSummary;                       // The status line the last scan ended with
};

#endif // HOSTSCANTAB_H
