#include "transport/serial_rtu_transport.h"

#include <QElapsedTimer>

namespace {

#ifdef _WIN32
QString normalizePortName(const QString &raw)
{
    QString name = raw.trimmed();
    if (name.isEmpty()) {
        return name;
    }
    if (name.startsWith("\\\\.\\", Qt::CaseInsensitive)) {
        return name;
    }
    if (name.startsWith("COM", Qt::CaseInsensitive)) {
        bool ok = false;
        const int index = name.mid(3).toInt(&ok);
        if (ok && index > 9) {
            return QStringLiteral("\\\\.\\") + name;
        }
    }
    return name;
}

BYTE mapParity(const QString &parity)
{
    const QString p = parity.trimmed().toUpper();
    if (p == "E") {
        return EVENPARITY;
    }
    if (p == "O") {
        return ODDPARITY;
    }
    return NOPARITY;
}

BYTE mapStopBits(int stopBits)
{
    return stopBits == 2 ? TWOSTOPBITS : ONESTOPBIT;
}

QString win32ErrorText(DWORD code)
{
    if (code == 0) {
        return "未知错误";
    }

    LPWSTR raw = nullptr;
    const DWORD length = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                                        nullptr,
                                        code,
                                        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                                        reinterpret_cast<LPWSTR>(&raw),
                                        0,
                                        nullptr);

    QString message = length > 0 && raw != nullptr ? QString::fromWCharArray(raw, static_cast<int>(length)).trimmed() : "未知错误";
    if (raw != nullptr) {
        LocalFree(raw);
    }
    return message;
}

QString formatWin32Error(const QString &prefix, DWORD code)
{
    return QString("%1: [Win32 %2] %3").arg(prefix).arg(code).arg(win32ErrorText(code));
}
#endif

} // namespace

bool SerialRtuTransport::open(const BusSessionConfig &config, QString *error)
{
    close();

    if (config.busType != BusType::Rs485) {
        if (error != nullptr) {
            *error = "SerialRtuTransport 仅支持 RS485";
        }
        health_ = LinkHealth::Offline;
        return false;
    }

#ifdef _WIN32
    config_ = config;
    const QString normalizedName = normalizePortName(config.rs485.portName);
    if (normalizedName.isEmpty()) {
        if (error != nullptr) {
            *error = "串口号为空";
        }
        health_ = LinkHealth::Offline;
        return false;
    }

    portHandle_ = CreateFileW(reinterpret_cast<LPCWSTR>(normalizedName.utf16()),
                              GENERIC_READ | GENERIC_WRITE,
                              0,
                              nullptr,
                              OPEN_EXISTING,
                              0,
                              nullptr);
    if (portHandle_ == INVALID_HANDLE_VALUE) {
        if (error != nullptr) {
            *error = formatWin32Error("串口打开失败", GetLastError());
        }
        health_ = LinkHealth::Offline;
        return false;
    }

    DCB dcb = {};
    dcb.DCBlength = sizeof(DCB);
    if (!GetCommState(portHandle_, &dcb)) {
        if (error != nullptr) {
            *error = formatWin32Error("读取串口配置失败", GetLastError());
        }
        close();
        return false;
    }

    // 使用 UI 配置覆盖串口参数，确保上位机与下位机参数一致。
    dcb.BaudRate = static_cast<DWORD>(config.rs485.baudRate);
    dcb.ByteSize = static_cast<BYTE>(config.rs485.dataBits);
    dcb.Parity = mapParity(config.rs485.parity);
    dcb.StopBits = mapStopBits(config.rs485.stopBits);
    dcb.fBinary = TRUE;
    dcb.fParity = dcb.Parity == NOPARITY ? FALSE : TRUE;

    if (!SetCommState(portHandle_, &dcb)) {
        if (error != nullptr) {
            *error = formatWin32Error("写入串口配置失败", GetLastError());
        }
        close();
        return false;
    }

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = 10;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 10;
    timeouts.WriteTotalTimeoutMultiplier = 1;
    timeouts.WriteTotalTimeoutConstant = 20;
    if (!SetCommTimeouts(portHandle_, &timeouts)) {
        if (error != nullptr) {
            *error = formatWin32Error("配置串口超时失败", GetLastError());
        }
        close();
        return false;
    }

    PurgeComm(portHandle_, PURGE_RXABORT | PURGE_RXCLEAR | PURGE_TXABORT | PURGE_TXCLEAR);
    health_ = LinkHealth::Online;
    return true;
#else
    if (error != nullptr) {
        *error = "当前平台未实现 SerialRtuTransport";
    }
    health_ = LinkHealth::Offline;
    return false;
#endif
}

void SerialRtuTransport::close()
{
#ifdef _WIN32
    if (portHandle_ != INVALID_HANDLE_VALUE) {
        CloseHandle(portHandle_);
        portHandle_ = INVALID_HANDLE_VALUE;
    }
#endif
    health_ = LinkHealth::Offline;
}

bool SerialRtuTransport::send(const ByteBuffer &data, QString *error)
{
#ifdef _WIN32
    if (portHandle_ == INVALID_HANDLE_VALUE) {
        if (error != nullptr) {
            *error = "串口未打开";
        }
        return false;
    }

    if (data.isEmpty()) {
        return true;
    }

    DWORD written = 0;
    const BOOL ok = WriteFile(portHandle_, data.constData(), static_cast<DWORD>(data.size()), &written, nullptr);
    if (!ok || written != static_cast<DWORD>(data.size())) {
        if (error != nullptr) {
            *error = formatWin32Error("串口发送失败", GetLastError());
        }
        health_ = LinkHealth::Degraded;
        return false;
    }

    health_ = LinkHealth::Online;
    return true;
#else
    Q_UNUSED(data)
    if (error != nullptr) {
        *error = "当前平台未实现 SerialRtuTransport";
    }
    return false;
#endif
}

std::optional<ByteBuffer> SerialRtuTransport::receive(int timeoutMs, QString *error)
{
#ifdef _WIN32
    if (portHandle_ == INVALID_HANDLE_VALUE) {
        if (error != nullptr) {
            *error = "串口未打开";
        }
        return std::nullopt;
    }

    const int budget = timeoutMs > 0 ? timeoutMs : 100;
    QElapsedTimer timer;
    timer.start();

    ByteBuffer response;
    char buffer[256] = {};

    while (timer.elapsed() < budget) {
        DWORD bytesRead = 0;
        const BOOL ok = ReadFile(portHandle_, buffer, sizeof(buffer), &bytesRead, nullptr);
        if (!ok) {
            if (error != nullptr) {
                *error = formatWin32Error("串口接收失败", GetLastError());
            }
            health_ = LinkHealth::Degraded;
            return std::nullopt;
        }

        if (bytesRead > 0) {
            response.append(buffer, static_cast<int>(bytesRead));

            DWORD commErrors = 0;
            COMSTAT status = {};
            if (ClearCommError(portHandle_, &commErrors, &status) && status.cbInQue == 0) {
                break;
            }
            continue;
        }

        Sleep(1);
    }

    if (response.isEmpty()) {
        if (error != nullptr) {
            *error = "串口接收超时";
        }
        health_ = LinkHealth::Degraded;
        return std::nullopt;
    }

    health_ = LinkHealth::Online;
    return response;
#else
    Q_UNUSED(timeoutMs)
    if (error != nullptr) {
        *error = "当前平台未实现 SerialRtuTransport";
    }
    return std::nullopt;
#endif
}

LinkHealth SerialRtuTransport::health() const
{
    return health_;
}
