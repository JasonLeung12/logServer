#include "LicenseClient.h"
#include "moc_LicenseClient.cpp"

LicenseClient* LicenseClient::instance() {
    static LicenseClient inst;
    return &inst;
}

LicenseClient::LicenseClient(QObject* parent) : QObject(parent) {
    m_socket = new QTcpSocket(this);
    m_heartbeatTimer = new QTimer(this);

    connect(m_socket, &QTcpSocket::connected, this, &LicenseClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &LicenseClient::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &LicenseClient::onSocketError);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &LicenseClient::onTimerHeartbeat);
}

void LicenseClient::init(const QString& ip, quint16 port, QString licenseId) {
    m_serverIp = ip;
    m_serverPort = port;
    m_licenseId = licenseId;
    m_socket->abort();
    m_socket->connectToHost(m_serverIp, m_serverPort);
}

void LicenseClient::onConnected() {
    m_heartbeatTimer->start(20000); // 20秒发一次心跳
    onTimerHeartbeat(); // 连接成功立即发一个
}

void LicenseClient::onDisconnected() {
    qDebug() << "[License] Disconnected. Stopping heartbeat.";
    m_heartbeatTimer->stop();

    onSocketError();
}

void LicenseClient::onSocketError() {
    m_heartbeatTimer->stop();

    QTimer::singleShot(3000, this, [this]() {
        if (m_socket->state() == QAbstractSocket::UnconnectedState)
            m_socket->connectToHost(m_serverIp, m_serverPort);
        });
}

void LicenseClient::onTimerHeartbeat() {
    sendPacket(0); 
}

void LicenseClient::sendKeyOperation(const QString& opName) {
    sendPacket(1, opName);
}
//固定报头+长度字段
//固定报头 = 魔数+长度
//魔数的作用是身份识别，长度指的是要发送的消息的长度，这里指的是json结构体的字节长度
void LicenseClient::sendPacket(int type, const QString& opName) {
    if (m_socket->state() != QAbstractSocket::ConnectedState) return;

    QJsonObject obj;
    obj["license_id"] = m_licenseId;
    obj["type"] = type;
    //关键操作
    if (type == 1) 
        obj["op_name"] = opName;
    //tcp传输的时纯字节流(bytes)，因此这里需要将jason转换为字节
    QByteArray body = QJsonDocument(obj).toJson(QJsonDocument::Compact);
	QJsonDocument(obj).toBinaryData();

    //创建报头
    QByteArray header;
    QDataStream ds(&header, QIODevice::WriteOnly);
    ds.setByteOrder(QDataStream::BigEndian);

    ds << MAGIC_NUMBER;
    ds << static_cast<quint32>(body.size());


    m_socket->write(header + body);
    m_socket->flush();
}