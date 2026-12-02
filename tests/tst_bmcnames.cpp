#include <QtTest>
#include <QProcess>
#include <QTemporaryDir>

#include "bmcnames.h"

using namespace BmcNames;

namespace {

// A stand-in curl serving a small Redfish tree per BMC address. The login
// comes on stdin (-K -) and must match FAKE/expected_cfg. Arguments are logged.
const char *kFakeCurl = R"SH(#!/bin/sh
out=''; url=''
while [ $# -gt 0 ]; do
  case "$1" in
    -o) out=$2; shift ;;
    -w|-H|--connect-timeout|--max-time|--noproxy|-X) shift ;;
    https://*) url=$1 ;;
  esac
  shift
done
cfg=$(cat)
echo "curl $url" >> "$FAKE/log"
host=${url#https://}; host=${host%%/*}
path=/${url#https://*/}
[ "$host" = 10.0.0.4 ] && { printf 000; exit 28; }
if [ "$cfg" != "$(cat "$FAKE/expected_cfg")" ]; then
  echo '{"error":{"message":"Unauthorized"}}' > "$out"; printf 401; exit 0
fi
case "$host" in
  10.0.0.1) hn=node01-bmc; fq=node01-bmc.cluster.local; sn=node01 ;;
  10.0.0.3) hn=''; fq=''; sn=localhost ;;
  10.0.0.5) hn='bad name'; fq=''; sn='' ;;
esac
case "$path" in
  /redfish/v1/Managers)
    printf '{"@odata.id": "/redfish/v1/Managers",\n "Members": [{"@odata.id": "/redfish/v1/Managers/bmc"}]}' > "$out" ;;
  /redfish/v1/Managers/bmc/EthernetInterfaces)
    echo '{"@odata.id": "/redfish/v1/Managers/bmc/EthernetInterfaces", "Members": [{"@odata.id": "/redfish/v1/Managers/bmc/EthernetInterfaces/usb0"}, {"@odata.id": "/redfish/v1/Managers/bmc/EthernetInterfaces/eth0"}]}' > "$out" ;;
  /redfish/v1/Managers/bmc/EthernetInterfaces/usb0)
    echo '{"@odata.id": "/redfish/v1/Managers/bmc/EthernetInterfaces/usb0", "Id": "usb0"}' > "$out" ;;
  /redfish/v1/Managers/bmc/EthernetInterfaces/eth0)
    printf '{"Id": "eth0",\n "HostName": "%s", "FQDN": "%s"}' "$hn" "$fq" > "$out" ;;
  /redfish/v1/Systems)
    echo '{"@odata.id": "/redfish/v1/Systems", "Members": [{"@odata.id": "/redfish/v1/Systems/System_0"}]}' > "$out" ;;
  /redfish/v1/Systems/System_0)
    printf '{"@odata.id": "/redfish/v1/Systems/System_0", "HostName": "%s", "PowerState": "On"}' "$sn" > "$out" ;;
  *) echo '{}' > "$out"; printf 404; exit 0 ;;
esac
printf 200
)SH";

} // namespace

class TestBmcNames : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    QString m_password = QStringLiteral("p@ss\"w'd $x\\y");

    void write(const QString &name, const QByteArray &content)
    {
        QFile f(m_dir.filePath(name));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(content);
    }

    QByteArray run(const QList<Login> &logins, bool withCurl = true)
    {
        QProcess p;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("PATH", withCurl ? m_dir.path() + ":/usr/bin:/bin" : QStringLiteral("/nonexistent"));
        env.insert("FAKE", m_dir.path());
        p.setProcessEnvironment(env);
        p.start("/bin/sh", {"-s"});
        p.write(script(logins));
        p.closeWriteChannel();
        p.waitForFinished(20000);
        return p.readAllStandardOutput();
    }

    static QStringList hostsOf(const QList<Login> &logins)
    {
        QStringList hosts;
        for (const Login &l : logins) hosts << l.host;
        return hosts;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        write("curl", kFakeCurl);
        QFile::setPermissions(m_dir.filePath("curl"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QString cfg = m_password;
        cfg.replace("\\", "\\\\").replace("\"", "\\\"");
        write("expected_cfg", QString("user = \"admin:%1\"").arg(cfg).toUtf8());
    }

    void readsNamesFromSeveralBmcs()
    {
        write("log", "");
        BmcPower::Credentials good{"admin", m_password};
        QList<Login> logins = {{"10.0.0.1", good}, {"10.0.0.2", {"admin", "wrong"}}, {"10.0.0.3", good},
                               {"10.0.0.4", good}, {"10.0.0.5", good}};
        QByteArray out = run(logins);
        QHash<QString, Names> names = parseOutput(out, hostsOf(logins));

        const Names one = names.value("10.0.0.1");
        QVERIFY(one.answered);
        QCOMPARE(one.hostName, QString("node01-bmc"));
        QCOMPARE(one.fqdn, QString("node01-bmc.cluster.local"));
        QCOMPARE(one.systemNames, QStringList{"node01"});

        const Names refused = names.value("10.0.0.2");
        QVERIFY(!refused.answered);
        QVERIFY(refused.authFailed);
        QVERIFY(refused.ownName().isEmpty());

        // No name set, and a server reporting only "localhost": nothing shown
        const Names unnamed = names.value("10.0.0.3");
        QVERIFY(unnamed.answered);
        QVERIFY(unnamed.ownName().isEmpty());
        QVERIFY(unnamed.systemNames.isEmpty());

        const Names unreachable = names.value("10.0.0.4");
        QVERIFY(!unreachable.answered);
        QVERIFY(!unreachable.authFailed);
        QVERIFY(unreachable.error.contains("no answer"));

        // A name that isn't a hostname is not shown
        const Names bad = names.value("10.0.0.5");
        QVERIFY(bad.answered);
        QVERIFY(bad.ownName().isEmpty());
    }

    void passwordNeverOnACommandLine()
    {
        write("log", "");
        run({{"10.0.0.1", {"admin", m_password}}});
        QFile log(m_dir.filePath("log"));
        QVERIFY(log.open(QIODevice::ReadOnly));
        QByteArray logged = log.readAll();
        QVERIFY(logged.contains("/redfish/v1/Managers"));
        QVERIFY(!logged.contains("p@ss"));
    }

    void noCurlSaysSo()
    {
        bool noCurl = false;
        QHash<QString, Names> names = parseOutput(run({{"10.0.0.1", {"admin", m_password}}}, false),
                                                  {"10.0.0.1"}, &noCurl);
        QVERIFY(noCurl);
        QVERIFY(!names.value("10.0.0.1").answered);
    }

    void cutOffOutputIsNotAName()
    {
        QHash<QString, Names> names = parseOutput("BN 10.0.0.9 node09-bmc - 200\n", {"10.0.0.1", "10.0.0.9"});
        QCOMPARE(names.value("10.0.0.9").hostName, QString("node09-bmc"));
        QVERIFY(!names.value("10.0.0.1").answered);
        QVERIFY(names.value("10.0.0.1").error.contains("cut off"));
        // Lines about hosts that weren't asked are ignored
        QVERIFY(!parseOutput("BN 10.0.0.7 x - 200\nEND\n", {"10.0.0.1"}).contains("10.0.0.7"));
    }

    void hostNameChecks()
    {
        QVERIFY(isValidHostName("node01-bmc.cluster.local"));
        QVERIFY(isValidHostName("idrac_ABC123"));
        QVERIFY(!isValidHostName("bad?name"));
        QVERIFY(!isValidHostName("-x"));
        QVERIFY(!isValidHostName(""));
        QVERIFY(isDefaultHostName("localhost"));
        QVERIFY(isDefaultHostName("LOCALHOST.localdomain"));
        QVERIFY(!isDefaultHostName("node01"));

        QVERIFY(sameHost("node01-bmc", "NODE01-BMC.cluster.local."));
        QVERIFY(sameHost("node01-bmc.a", "node01-bmc.a."));
        QVERIFY(!sameHost("node01-bmc.a", "node01-bmc.b"));
        QVERIFY(!sameHost("node01-bmc", "node02-bmc"));
        QVERIFY(!sameHost("", ""));
    }
};

QTEST_MAIN(TestBmcNames)
#include "tst_bmcnames.moc"
