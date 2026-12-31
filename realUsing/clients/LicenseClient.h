#ifndef LICENSECLIENT_H
#define LICENSECLIENT_H

#include <QObject>
#include <qtcpsocket.h>
#include <QTimer>
#include <QJsonObject>
#include <QJsonDocument>
#include <QtEndian>
#include <QDataStream>
#include <QUdpSocket>

class LicenseClient : public QObject
{
	Q_OBJECT
public:
    static LicenseClient* instance();

    // 初始化：设置服务器地址、端口和本机的许可证ID
    void init(const QString& ip, quint16 port, QString licenseId);

    // 发送关键操作包 (由业务代码在点击按钮或执行计算时调用)
    void sendKeyOperation(const QString& opName);

    QTcpSocket* m_socket;

public Q_SLOTS:
    void onTimerHeartbeat();
    void onSocketError();
    void onConnected();
    void onDisconnected();

private:
    explicit LicenseClient(QObject* parent = nullptr);
    void sendPacket(int type, const QString& opName = "");

    
    QTimer* m_heartbeatTimer;

    QString m_serverIp;
    quint16 m_serverPort;
    QString m_licenseId;

    const quint16 MAGIC_NUMBER = 0x55AA;
};

#endif