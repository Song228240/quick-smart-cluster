#include "serialmanager.h"

#include <QDebug>

SerialManager &SerialManager::getInstance()
{
    static SerialManager instance;
    return instance;
}

SerialManager::SerialManager()
    : QObject(nullptr)
    , m_outLightVisible(true)
    , m_innerLightVisible(true)
{
    connect(&m_serialPort, &QSerialPort::readyRead, this, &SerialManager::onReadyRead);
}

SerialManager::~SerialManager()
{
    stop();
}

bool SerialManager::outLightVisible() const
{
    return m_outLightVisible;
}

bool SerialManager::innerLightVisible() const
{
    return m_innerLightVisible;
}

bool SerialManager::start(const QString &portName, int baudRate)
{
    if (m_serialPort.isOpen()) {
        if (m_serialPort.portName() == portName && m_serialPort.baudRate() == baudRate) {
            return true;
        }
        m_serialPort.close();
    }

    m_serialPort.setPortName(portName);
    m_serialPort.setBaudRate(baudRate);
    m_serialPort.setDataBits(QSerialPort::Data8);
    m_serialPort.setParity(QSerialPort::NoParity);
    m_serialPort.setStopBits(QSerialPort::OneStop);
    m_serialPort.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serialPort.open(QIODevice::ReadOnly)) {
        qWarning() << "Serial open failed:" << m_serialPort.errorString();
        return false;
    }

    qDebug() << "Serial opened:" << portName << "baud:" << baudRate;
    return true;
}

void SerialManager::stop()
{
    if (m_serialPort.isOpen()) {
        m_serialPort.close();
    }
}

void SerialManager::parseCommand(const QString &cmd)
{
    const QString command = cmd.trimmed();
    if (command.isEmpty()) {
        return;
    }

    // Replace these strings with your actual serial protocol values.
    if (command == "OUT_OFF") {
        setOutLightVisible(false);
    } else if (command == "OUT_ON") {
        setOutLightVisible(true);
    } else if (command == "INNER_OFF") {
        setInnerLightVisible(false);
    } else if (command == "INNER_ON") {
        setInnerLightVisible(true);
    }

    qDebug() << "Serial command:" << command;
}

void SerialManager::onReadyRead()
{
    m_rxBuffer += m_serialPort.readAll();

    // Line-based protocol: one command per line, ending with '\n'.
    int newLineIndex = m_rxBuffer.indexOf('\n');
    while (newLineIndex >= 0) {
        const QByteArray line = m_rxBuffer.left(newLineIndex).trimmed();
        m_rxBuffer.remove(0, newLineIndex + 1);
        if (!line.isEmpty()) {
            parseCommand(QString::fromUtf8(line));
        }
        newLineIndex = m_rxBuffer.indexOf('\n');
    }
}

void SerialManager::setOutLightVisible(bool visible)
{
    if (m_outLightVisible == visible) {
        return;
    }
    m_outLightVisible = visible;
    emit outLightVisibleChanged();
}

void SerialManager::setInnerLightVisible(bool visible)
{
    if (m_innerLightVisible == visible) {
        return;
    }
    m_innerLightVisible = visible;
    emit innerLightVisibleChanged();
}
