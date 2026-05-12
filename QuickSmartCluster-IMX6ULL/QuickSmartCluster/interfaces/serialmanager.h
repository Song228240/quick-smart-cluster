#ifndef SERIALMANAGER_H
#define SERIALMANAGER_H

#include <QObject>
#include <QtSerialPort/QSerialPort>

class SerialManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool outLightVisible READ outLightVisible NOTIFY outLightVisibleChanged)
    Q_PROPERTY(bool innerLightVisible READ innerLightVisible NOTIFY innerLightVisibleChanged)
public:
    static SerialManager& getInstance();

    SerialManager(const SerialManager&) = delete;
    SerialManager& operator=(const SerialManager&) = delete;

    bool outLightVisible() const;
    bool innerLightVisible() const;

    Q_INVOKABLE bool start(const QString& portName, int baudRate = 115200);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void parseCommand(const QString& cmd);

signals:
    void outLightVisibleChanged();
    void innerLightVisibleChanged();

private slots:
    void onReadyRead();

private:
    SerialManager();
    ~SerialManager();

    void setOutLightVisible(bool visible);
    void setInnerLightVisible(bool visible);

    QSerialPort m_serialPort;
    QByteArray m_rxBuffer;
    bool m_outLightVisible;
    bool m_innerLightVisible;
};

#endif // SERIALMANAGER_H
