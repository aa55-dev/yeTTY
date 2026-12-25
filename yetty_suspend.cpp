#include "dbus_common.hpp"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDebug>
#include <QProcess>
#include <QRegularExpression>
#include <csignal>
#include <cstdlib>
#include <expected>
#include <format>

static void printUsage()
{
    puts("USAGE: yetty_suspend PORT_NAME PROGRAM PROGRAM_ARGS");
}

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
static volatile std::sig_atomic_t signalReceived = false;

static void onSignal(int signal)
{
    signalReceived = signal;
}

static void installSignalHandlers()
{
    struct sigaction sa {};
    sa.sa_handler = &onSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    ::sigaction(SIGINT, &sa, nullptr);
    ::sigaction(SIGTERM, &sa, nullptr);
    ::sigaction(SIGHUP, &sa, nullptr);
}

[[nodiscard]] static int handleReply(const QDBusReply<QString>& reply)
{
    if (!reply.isValid()) {
        qCritical() << "Failed to communicate with yeTTY: " << reply.error();
        return -1;
    }
    const auto v = reply.value();
    if (v == DBUS_RESULT_SUCCESS) {
        return 0;
    }
    qCritical() << "Error: " << v;
    return -1;
}

[[nodiscard]] static int stop(QDBusInterface& dbusIface, const QString& portName)
{
    const QDBusReply<QString> reply = dbusIface.call(QStringLiteral("control"), portName, DBUS_STOP);
    return handleReply(reply);
}

[[nodiscard]] static int start(QDBusInterface& dbusIface, const QString& portName)
{
    const QDBusReply<QString> reply = dbusIface.call(QStringLiteral("control"), portName, DBUS_START);
    return handleReply(reply);
}

[[nodiscard]] static std::expected<QString, QStringList> getServiceName(QDBusConnection& connection, const QString& portName)
{
    const auto result = connection.interface()->registeredServiceNames();

    if (!result.isValid()) {
        return std::unexpected { QStringList {} };
    }

    const QRegularExpression exp(DBUS_SERVICE_REGEX);
    const auto serviceNameList = result.value().filter(exp);

    QStringList activePorts;

    for (const auto& serviceName : serviceNameList) {
        QDBusInterface dbusIface(serviceName, QStringLiteral("/"), DBUS_INTERFACE_NAME);
        const QDBusReply<QString> reply = dbusIface.call(QStringLiteral("portName"));

        if (!reply.isValid()) {
            continue;
        }
        if (reply.value() == portName) {
            return serviceName;
        }

        activePorts.append(reply.value());
    }

    return std::unexpected { activePorts };
}

// NOLINTNEXTLINE(cppcoreguidelines-avoid-c-arrays,hicpp-avoid-c-arrays,modernize-avoid-c-arrays)
static int run(int argc, char* argv[], const QString& portName, QDBusInterface& dbusIface)
{
    if (stop(dbusIface, portName)) {
        throw std::runtime_error("Failed to stop yetty");
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    const QString program = argv[2];
    QStringList argList;
    for (int i = 3; i < argc; i++) {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        argList << argv[i];
    }

    QProcess process;
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.start(program, argList);

    if (!process.waitForStarted(-1)) {
        const auto msg = QStringLiteral("Failed to start: %1").arg(process.errorString()).toStdString();
        throw std::runtime_error(msg);
    }

    while (!process.waitForFinished(1000)) {
        if (signalReceived) {
            process.terminate();
            if (!process.waitForFinished(1000)) {
                qWarning() << "Failed to stop process, attempting to kill";
                process.kill();
                process.waitForFinished(-1);
            }
            break;
        }
    }

    if (process.exitStatus() != QProcess::NormalExit) {
        if (signalReceived) {
            const auto copy = signalReceived;
            throw std::runtime_error(std::format("Received signal {}", copy));
        }
        throw std::runtime_error("Process crashed");
    }

    return process.exitCode();
}

int main(int argc, char* argv[])
{
    const QCoreApplication app(argc, argv);
    installSignalHandlers();

    if (argc < 3) {
        printUsage();
        return -1;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic)
    QString portName = argv[1];

    static constexpr const std::string_view DEV_PREFIX = "/dev/";

    // Remove the "/dev/" from "/dev/ttyUSB0" since yeTTY only uses the port name ("ttyUSB0")
    if (portName.startsWith(QString::fromLatin1(DEV_PREFIX.data(), DEV_PREFIX.size()))) {
        portName.remove(0, DEV_PREFIX.size());
    }

    if (!portName.startsWith(QStringLiteral("tty"))) {
        printUsage();
        return -1;
    }

    auto connection = QDBusConnection::sessionBus();

    if (!connection.isConnected()) {
        qCritical() << "Could not connect to dbus";
        return -1;
    }

    const auto serviceName = getServiceName(connection, portName);

    if (!serviceName) {
        qCritical("Failed to find yeTTY on %s", qUtf8Printable(portName));
        const auto& list = serviceName.error();
        if (!list.empty()) {
            qCritical("yeTTY is running on: %s", qUtf8Printable(list.join(QStringLiteral(", "))));
        }
        return -1;
    }

    QDBusInterface dbusIface(serviceName.value(), QStringLiteral("/"), DBUS_INTERFACE_NAME);
    if (!dbusIface.isValid()) {
        const auto err = connection.lastError();
        const auto errMsg = err.type() == QDBusError::ServiceUnknown ? QStringLiteral("Is yeTTY running?") : err.message();
        qCritical("connection error: %s", qUtf8Printable(errMsg));

        return -1;
    }

    int exitCode = -1;
    try {
        exitCode = run(argc, argv, portName, dbusIface);
    } catch (std::runtime_error& e) {
        qCritical() << "Failed to run program: " << e.what();
    }

    if (start(dbusIface, portName)) {
        qCritical() << "Failed to restart yetty";
        return -1;
    }

    return exitCode;
}
