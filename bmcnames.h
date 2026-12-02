#ifndef BMCNAMES_H
#define BMCNAMES_H

// Reads the hostnames BMCs report about themselves, logged in to Redfish
// with their saved BMC logins, on the host that can reach them (as the BMC
// power commands do, see bmcpower.h):
//   GET /redfish/v1/Managers/<id>/EthernetInterfaces/<nic>  -> HostName, FQDN
//   GET /redfish/v1/Systems/<id>                            -> HostName of the server
// Nothing is guessed: a BMC that can't be asked, or that has no name set,
// gives no name. The script goes to "sh -s" on stdin and curl reads each
// login from a here-doc (-K -), so no password shows on a command line.

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include "bmcpower.h"
#include "sshconnection.h"

class QProcess;
class QThread;
class SftpWorker;

namespace BmcNames {

struct Login {
    QString host;                     // The BMC's IP address
    BmcPower::Credentials credentials;
};

// What one BMC said
struct Names {
    bool answered = false;    // It let us log in and answered
    bool authFailed = false;  // It refused the login
    QString error;            // Why it gave no names, for a tooltip
    QString hostName;         // The BMC's own HostName (empty: none set)
    QString fqdn;             // The BMC's own FQDN (empty: none set)
    bool defaultName = false; // It reported only "localhost" or similar
    QStringList systemNames;  // HostName of each server it manages
    // HostName, else FQDN
    QString ownName() const { return hostName.isEmpty() ? fqdn : hostName; }
};

// The script for "sh -s" on the host that reaches the BMCs
QByteArray script(const QList<Login> &logins);

// Names per BMC address. A BMC in logins that printed nothing gets an error.
// noCurl is set when the host had no curl to ask with.
QHash<QString, Names> parseOutput(const QByteArray &output, const QStringList &hosts, bool *noCurl = nullptr);

// A usable hostname: letters, digits, '-', '_' and dots, nothing else
bool isValidHostName(const QString &name);
// "localhost", "localhost.localdomain": the factory default, not a real name
bool isDefaultHostName(const QString &name);
// The same host, ignoring case and a trailing dot; a short name matches the
// first label of a full one ("node01" and "node01.cluster")
bool sameHost(const QString &a, const QString &b);

// Runs the script on via over SSH (throughVia), or on this computer
class Reader : public QObject
{
    Q_OBJECT
public:
    Reader(const SSHConnection &via, bool throughVia, const QList<Login> &logins, QObject *parent = nullptr);
    ~Reader() override;
    void start();

signals:
    // error: the script couldn't run at all (login to via failed, no curl...)
    void finished(const QHash<QString, BmcNames::Names> &names, const QString &error);

private:
    void finish(const QString &problem, bool failedToRun);

    SSHConnection m_via;
    bool m_throughVia;
    QList<Login> m_logins;
    QThread *m_thread = nullptr;
    SftpWorker *m_worker = nullptr;
    QProcess *m_process = nullptr;
    QByteArray m_output;
    QByteArray m_stderr;
    bool m_started = false;
    bool m_finished = false;
};

} // namespace BmcNames

#endif // BMCNAMES_H
