// BMC hostnames read over authenticated Redfish (see bmcnames.h)
#include "bmcnames.h"
#include "sftpworker.h"

#include <QProcess>
#include <QRegularExpression>
#include <QThread>

namespace BmcNames {

namespace {

const int kParallel = 16;

QString shellQuote(const QString &text)
{
    QString escaped = text;
    escaped.replace('\'', "'\\''");
    return '\'' + escaped + '\'';
}

QString curlConfigQuote(const QString &text)
{
    QString escaped = text;
    escaped.replace('\\', "\\\\").replace('"', "\\\"");
    return '"' + escaped + '"';
}

QString httpProblem(const QString &code)
{
    if (code == "000" || code.isEmpty()) return QStringLiteral("no answer on https (port 443)");
    if (code == "401" || code == "403") return QStringLiteral("it refused the saved BMC login");
    return QString("it answered HTTP %1").arg(code);
}

QString field(const QString &value)
{
    return value == "-" ? QString() : value;
}

} // namespace

bool isValidHostName(const QString &name)
{
    static const QRegularExpression pattern(
        "^[A-Za-z0-9_]([A-Za-z0-9_-]*[A-Za-z0-9_])?(\\.[A-Za-z0-9_]([A-Za-z0-9_-]*[A-Za-z0-9_])?)*\\.?$");
    return !name.isEmpty() && name.size() <= 253 && pattern.match(name).hasMatch();
}

bool isDefaultHostName(const QString &name)
{
    QString n = name.toLower();
    if (n.endsWith('.')) n.chop(1);
    return n == "localhost" || n.startsWith("localhost.");
}

bool sameHost(const QString &a, const QString &b)
{
    QString x = a.trimmed().toLower(), y = b.trimmed().toLower();
    if (x.endsWith('.')) x.chop(1);
    if (y.endsWith('.')) y.chop(1);
    if (x.isEmpty() || y.isEmpty()) return false;
    if (x.contains('.') && y.contains('.')) return x == y;
    return x.section('.', 0, 0) == y.section('.', 0, 0);
}

QByteArray script(const QList<Login> &logins)
{
    QString s;
    s += R"SH(if ! command -v curl >/dev/null 2>&1; then echo NOCURL; echo END; exit 0; fi
T=$(mktemp -d 2>/dev/null) || { T=/tmp/bmcnames.$$; mkdir -m 700 "$T" || exit 1; }
trap 'rm -rf "$T"' EXIT
one() { tr '\r\n\t' '   '; }
val() { one < "$F" | grep -o "\"$1\" *: *\"[^\"]*\"" | head -1 | sed 's/^.*: *"//; s/"$//' | tr ' ' '?'; }
ids() { one < "$F" | grep -o '"@odata.id" *: *"[^"]*"' | sed 's/^.*: *"//; s/"$//' | grep "^$1/[^/]*$" | head -8; }
rf() {
  $CF | curl -sk --noproxy '*' --connect-timeout 8 --max-time 20 -H 'Accept: application/json' \
    -o "$F" -w '%{http_code}' -K - "https://$H$1" 2>/dev/null
}
look() {
  H=$1; CF=$2; F="$T/$1"; last=200
  c=$(rf /redfish/v1/Managers)
  if [ "$c" != 200 ]; then echo "NF $H $c"; return; fi
  bn=''; bf=''
  for m in $(ids /redfish/v1/Managers); do
    c=$(rf "$m/EthernetInterfaces")
    [ "$c" = 200 ] || { last=$c; continue; }
    for e in $(ids "$m/EthernetInterfaces"); do
      c=$(rf "$e")
      [ "$c" = 200 ] || { last=$c; continue; }
      bn=$(val HostName); bf=$(val FQDN)
      [ -n "$bn$bf" ] && break 2
    done
  done
  echo "BN $H ${bn:--} ${bf:--} $last"
  c=$(rf /redfish/v1/Systems)
  if [ "$c" = 200 ]; then
    for sy in $(ids /redfish/v1/Systems); do
      c=$(rf "$sy")
      [ "$c" = 200 ] || continue
      n=$(val HostName)
      echo "SN $H $sy ${n:--}"
    done
  fi
}
)SH";
    // One function per BMC that prints its curl login; the config line
    // starts with "user = ", so it can never end the here-doc early
    for (int i = 0; i < logins.size(); ++i) {
        QString login = logins[i].credentials.username + ':' + logins[i].credentials.password;
        login.remove('\n').remove('\r');
        s += QString("c%1() { cat <<'BMC_LOGIN_END'\nuser = %2\nBMC_LOGIN_END\n}\n")
                 .arg(i).arg(curlConfigQuote(login));
    }
    s += "n=0\n";
    for (int i = 0; i < logins.size(); ++i) {
        s += QString("look %1 c%2 &\n").arg(shellQuote(logins[i].host.trimmed())).arg(i);
        s += QString("n=$((n+1)); [ $((n%%1)) -eq 0 ] && wait\n").arg(kParallel);
    }
    s += "wait\necho END\n";
    return s.toUtf8();
}

QHash<QString, Names> parseOutput(const QByteArray &output, const QStringList &hosts, bool *noCurl)
{
    QHash<QString, Names> result;
    bool sawEnd = false, curlMissing = false;
    for (const QByteArray &raw : output.split('\n')) {
        QString line = QString::fromUtf8(raw).trimmed();
        if (line.isEmpty()) continue;
        QStringList f = line.split(' ', Qt::SkipEmptyParts);
        const QString &tag = f[0];
        if (tag == "END") {
            sawEnd = true;
        } else if (tag == "NOCURL") {
            curlMissing = true;
        } else if (tag == "NF" && f.size() >= 2 && hosts.contains(f[1])) {
            Names &n = result[f[1]];
            QString code = f.value(2);
            n.authFailed = code == "401" || code == "403";
            n.error = httpProblem(code);
        } else if (tag == "BN" && f.size() >= 5 && hosts.contains(f[1])) {
            Names &n = result[f[1]];
            n.answered = true;
            QString host = field(f[2]), fqdn = field(f[3]);
            for (QString *name : {&host, &fqdn}) {
                if (!isValidHostName(*name)) {
                    name->clear();
                } else if (isDefaultHostName(*name)) {
                    n.defaultName = true;
                    name->clear();
                }
            }
            n.hostName = host;
            n.fqdn = fqdn;
            if (n.ownName().isEmpty() && (f[4] == "401" || f[4] == "403")) {
                n.answered = false;
                n.authFailed = true;
                n.error = httpProblem(f[4]);
            }
        } else if (tag == "SN" && f.size() >= 4 && hosts.contains(f[1])) {
            Names &n = result[f[1]];
            QString name = field(f[3]);
            if (isValidHostName(name) && !isDefaultHostName(name) && !n.systemNames.contains(name, Qt::CaseInsensitive)) {
                n.systemNames << name;
            }
        }
    }
    for (const QString &host : hosts) {
        Names &n = result[host];
        if (!n.answered && n.error.isEmpty()) {
            n.error = curlMissing ? QStringLiteral("curl is not installed where the scan ran")
                    : sawEnd ? QStringLiteral("it gave no answer")
                             : QStringLiteral("the lookup was cut off before it finished");
        }
    }
    if (noCurl) *noCurl = curlMissing;
    return result;
}

Reader::Reader(const SSHConnection &via, bool throughVia, const QList<Login> &logins, QObject *parent)
    : QObject(parent), m_via(via), m_throughVia(throughVia), m_logins(logins)
{
}

Reader::~Reader()
{
    if (m_worker) SftpWorker::retire(m_thread, m_worker);
    if (m_process) {
        m_process->disconnect();
        m_process->kill();
    }
}

void Reader::start()
{
    QByteArray input = script(m_logins);
    if (!m_throughVia) {
        m_process = new QProcess(this);
        connect(m_process, &QProcess::readyReadStandardOutput, this, [this]() {
            m_output += m_process->readAllStandardOutput();
        });
        connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                [this](int, QProcess::ExitStatus) {
            m_output += m_process->readAllStandardOutput();
            finish(QString::fromUtf8(m_process->readAllStandardError()).trimmed(), false);
        });
        connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) finish("Could not run /bin/sh on this computer.", true);
        });
        m_process->start("/bin/sh", QStringList() << "-s");
        m_process->write(input);
        m_process->closeWriteChannel();
        return;
    }

    m_thread = new QThread(this);
    m_worker = new SftpWorker(m_via);
    m_worker->moveToThread(m_thread);
    connect(m_worker, &SftpWorker::commandOutput, this, [this](const QByteArray &data) { m_output += data; });
    connect(m_worker, &SftpWorker::commandErrorOutput, this, [this](const QByteArray &data) {
        m_stderr = (m_stderr + data).right(2048);
    });
    connect(m_worker, &SftpWorker::step, this, [this](const QString &step) {
        if (step == "Running command") m_started = true;
    });
    connect(m_worker, &SftpWorker::commandFinished, this, [this](int, const QString &error) {
        SftpWorker::retire(m_thread, m_worker);
        m_worker = nullptr;
        m_thread = nullptr;
        if (!error.isEmpty() && !m_started) {
            finish(QString("Could not log in to %1 (%2) to reach the BMCs:\n%3")
                       .arg(m_via.name, m_via.host, error), true);
        } else {
            finish(error, false);
        }
    });
    m_thread->start();
    QMetaObject::invokeMethod(m_worker, "runCommandWithInput", Qt::QueuedConnection,
                              Q_ARG(QString, QStringLiteral("sh -s")), Q_ARG(QByteArray, input));
}

void Reader::finish(const QString &problem, bool failedToRun)
{
    if (m_finished) return;
    m_finished = true;
    QStringList hosts;
    for (const Login &login : m_logins) hosts << login.host.trimmed();
    QHash<QString, Names> names;
    QString error;
    if (failedToRun) {
        error = problem;
    } else {
        bool noCurl = false;
        names = parseOutput(m_output, hosts, &noCurl);
        if (noCurl) error = QStringLiteral("The host the scan ran on has no curl, so the BMCs were not asked for their names.");
    }
    emit finished(names, error);
}

} // namespace BmcNames
