#include "amaplocationweatherclient.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

namespace {

/*
 * @brief: 【请填写】高德开放平台「Web服务」类型 Key；若此处留空，则自动使用环境变量 QSC_AMAP_WEB_KEY。
 * @note: 勿将真实 Key 提交到公开仓库；演示可仅用环境变量注入。
 */
const QString kUserAmapWebServiceKeyInSource = QStringLiteral("367bc428acfcf3ec0b78ea754acfb77f");

/*
 * @brief: 判断高德 JSON 顶层 status 是否为成功（兼容字符串 "1" 与整数 1）。
 */
bool gaodeStatusOk(const QJsonObject &root)
{
    const QJsonValue st = root.value(QStringLiteral("status"));
    if (st.isString())
        return st.toString() == QLatin1String("1");
    return st.toInt() == 1;
}

} // namespace

AmapLocationWeatherClient::AmapLocationWeatherClient(QObject *parent)
    : QObject(parent)
{
}

AmapLocationWeatherClient::~AmapLocationWeatherClient()
{
    abortActiveReplies();
}

void AmapLocationWeatherClient::setLatitude(double v)
{
    if (qFuzzyCompare(1.0 + m_latitude, 1.0 + v))
        return;
    m_latitude = v;
    emit latitudeChanged();
}

void AmapLocationWeatherClient::setLongitude(double v)
{
    if (qFuzzyCompare(1.0 + m_longitude, 1.0 + v))
        return;
    m_longitude = v;
    emit longitudeChanged();
}

/*
 * @brief: 设置静态地图缩放级别并夹紧到高德允许的 [1,17]。
 * @param: z — 目标级别；来自 QML 弹窗 +/-。
 * @retval: 无。
 */
void AmapLocationWeatherClient::setStaticMapZoom(int z)
{
    const int clamped = z < 1 ? 1 : (z > 17 ? 17 : z);
    if (m_staticMapZoom == clamped)
        return;
    m_staticMapZoom = clamped;
    emit staticMapZoomChanged();
}

QString AmapLocationWeatherClient::resolvedApiKey() const
{
    if (!kUserAmapWebServiceKeyInSource.trimmed().isEmpty())
        return kUserAmapWebServiceKeyInSource.trimmed();
    return QString::fromUtf8(qgetenv("QSC_AMAP_WEB_KEY")).trimmed();
}

void AmapLocationWeatherClient::setNetworkBusy(bool busy)
{
    if (m_networkBusy == busy)
        return;
    m_networkBusy = busy;
    emit networkBusyChanged();
}

void AmapLocationWeatherClient::setLastError(const QString &msg)
{
    if (m_lastErrorMessage == msg)
        return;
    m_lastErrorMessage = msg;
    emit lastErrorMessageChanged();
}

void AmapLocationWeatherClient::abortActiveReplies()
{
    if (m_regeoReply) {
        m_regeoReply->disconnect(this);
        m_regeoReply->abort();
        m_regeoReply->deleteLater();
        m_regeoReply = nullptr;
    }
    if (m_weatherReply) {
        m_weatherReply->disconnect(this);
        m_weatherReply->abort();
        m_weatherReply->deleteLater();
        m_weatherReply = nullptr;
    }
}

void AmapLocationWeatherClient::clearWeatherFields()
{
    m_weatherPhenomenon.clear();
    m_temperatureText.clear();
    m_humidityText.clear();
    m_windSummary.clear();
    m_weatherReportTime.clear();
    emit weatherPhenomenonChanged();
    emit temperatureTextChanged();
    emit humidityTextChanged();
    emit windSummaryChanged();
    emit weatherReportTimeChanged();
}

void AmapLocationWeatherClient::applyCoordinatesAndRefresh(double latitude, double longitude)
{
    bool latDiff = !qFuzzyCompare(1.0 + m_latitude, 1.0 + latitude);
    bool lonDiff = !qFuzzyCompare(1.0 + m_longitude, 1.0 + longitude);
    m_latitude = latitude;
    m_longitude = longitude;
    if (latDiff)
        emit latitudeChanged();
    if (lonDiff)
        emit longitudeChanged();
    refreshLocationAndWeather();
}

void AmapLocationWeatherClient::refreshLocationAndWeather()
{
    const QString key = resolvedApiKey();
    if (key.isEmpty()) {
        setLastError(QStringLiteral(
            "未配置高德 Key：请在 amaplocationweatherclient.cpp 填写 kUserAmapWebServiceKeyInSource，或设置环境变量 QSC_AMAP_WEB_KEY。"));
        setNetworkBusy(false);
        return;
    }

    setLastError(QString());
    clearWeatherFields();

    m_formattedAddress.clear();
    m_adcode.clear();
    emit formattedAddressChanged();
    emit adcodeChanged();

    abortActiveReplies();
    setNetworkBusy(true);
    beginRegeoRequest();
}

void AmapLocationWeatherClient::beginRegeoRequest()
{
    /*
     * @brief: 逆地理编码 HTTPS（参见 https://lbs.amap.com/api/webservice/guide/api/georegeo 逆地理部分）。
     * @note: location = 经度,纬度；小数位不超过 6 位。
     */
    const QString loc = QStringLiteral("%1,%2")
                            .arg(QString::number(m_longitude, 'f', 6))
                            .arg(QString::number(m_latitude, 'f', 6));

    QUrl url(QStringLiteral("https://restapi.amap.com/v3/geocode/regeo"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("location"), loc);
    q.addQueryItem(QStringLiteral("extensions"), QStringLiteral("base"));
    q.addQueryItem(QStringLiteral("output"), QStringLiteral("json"));
    q.addQueryItem(QStringLiteral("key"), resolvedApiKey());
    url.setQuery(q);

    QNetworkRequest req(url);
    m_regeoReply = m_nam.get(req);
    QObject::connect(m_regeoReply, &QNetworkReply::finished, this, &AmapLocationWeatherClient::onRegeoFinished);
}

void AmapLocationWeatherClient::beginWeatherRequest(const QString &cityAdcode)
{
    if (cityAdcode.trimmed().isEmpty()) {
        setLastError(QStringLiteral("天气请求跳过：adcode 为空。"));
        setNetworkBusy(false);
        return;
    }

    /*
     * @brief: 实况天气 extensions=base → lives；参见 https://lbs.amap.com/api/webservice/guide/api-advanced/weatherinfo
     */
    QUrl url(QStringLiteral("https://restapi.amap.com/v3/weather/weatherInfo"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("city"), cityAdcode.trimmed());
    q.addQueryItem(QStringLiteral("extensions"), QStringLiteral("base"));
    q.addQueryItem(QStringLiteral("output"), QStringLiteral("json"));
    q.addQueryItem(QStringLiteral("key"), resolvedApiKey());
    url.setQuery(q);

    QNetworkRequest req(url);
    m_weatherReply = m_nam.get(req);
    QObject::connect(m_weatherReply, &QNetworkReply::finished, this, &AmapLocationWeatherClient::onWeatherFinished);
}

void AmapLocationWeatherClient::onRegeoFinished()
{
    QNetworkReply *reply = m_regeoReply;
    m_regeoReply = nullptr;
    if (!reply)
        return;

    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        setLastError(QStringLiteral("逆地理请求失败：%1").arg(reply->errorString()));
        setNetworkBusy(false);
        return;
    }

    QJsonParseError perr{};
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
        setLastError(QStringLiteral("逆地理 JSON 解析失败。"));
        setNetworkBusy(false);
        return;
    }

    const QJsonObject root = doc.object();
    if (!gaodeStatusOk(root)) {
        const QString info = root.value(QStringLiteral("info")).toString();
        setLastError(QStringLiteral("逆地理业务失败：%1").arg(info.isEmpty() ? QStringLiteral("未知") : info));
        setNetworkBusy(false);
        return;
    }

    const QJsonObject regeo = root.value(QStringLiteral("regeocode")).toObject();
    const QString formatted = regeo.value(QStringLiteral("formatted_address")).toString().trimmed();
    const QJsonObject addrComp = regeo.value(QStringLiteral("addressComponent")).toObject();
    const QString adcode = addrComp.value(QStringLiteral("adcode")).toVariant().toString().trimmed();

    m_formattedAddress = formatted.isEmpty() ? QStringLiteral("（无结构化地址）") : formatted;
    m_adcode = adcode;
    emit formattedAddressChanged();
    emit adcodeChanged();

    beginWeatherRequest(m_adcode);
}

void AmapLocationWeatherClient::onWeatherFinished()
{
    QNetworkReply *reply = m_weatherReply;
    m_weatherReply = nullptr;
    if (!reply)
        return;

    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        setLastError(QStringLiteral("天气请求失败：%1").arg(reply->errorString()));
        setNetworkBusy(false);
        return;
    }

    QJsonParseError perr{};
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
        setLastError(QStringLiteral("天气 JSON 解析失败。"));
        setNetworkBusy(false);
        return;
    }

    const QJsonObject root = doc.object();
    if (!gaodeStatusOk(root)) {
        const QString info = root.value(QStringLiteral("info")).toString();
        setLastError(QStringLiteral("天气业务失败：%1").arg(info.isEmpty() ? QStringLiteral("未知") : info));
        setNetworkBusy(false);
        return;
    }

    const QJsonArray lives = root.value(QStringLiteral("lives")).toArray();
    if (lives.isEmpty()) {
        setLastError(QStringLiteral("天气结果为空（无 lives）。"));
        setNetworkBusy(false);
        return;
    }

    const QJsonObject w = lives.at(0).toObject();
    m_weatherPhenomenon = w.value(QStringLiteral("weather")).toString();
    m_temperatureText = w.value(QStringLiteral("temperature")).toString().trimmed();
    if (!m_temperatureText.isEmpty())
        m_temperatureText.append(QStringLiteral("℃"));

    const QString hum = w.value(QStringLiteral("humidity")).toString().trimmed();
    m_humidityText = hum.isEmpty() ? QString() : QStringLiteral("湿度 %1%").arg(hum);

    const QString wd = w.value(QStringLiteral("winddirection")).toString().trimmed();
    const QString wp = w.value(QStringLiteral("windpower")).toString().trimmed();
    if (!wd.isEmpty() || !wp.isEmpty())
        m_windSummary = QStringLiteral("%1 %2").arg(wd, wp).trimmed();
    else
        m_windSummary.clear();

    m_weatherReportTime = w.value(QStringLiteral("reporttime")).toString();

    emit weatherPhenomenonChanged();
    emit temperatureTextChanged();
    emit humidityTextChanged();
    emit windSummaryChanged();
    emit weatherReportTimeChanged();

    setNetworkBusy(false);
}

QString AmapLocationWeatherClient::staticMapUrl1024() const
{
    const QString key = resolvedApiKey();
    if (key.isEmpty())
        return QString();

    /*
     * @brief: 静态地图 https://lbs.amap.com/api/webservice/guide/api/staticmaps
     */
    const QString loc = QStringLiteral("%1,%2")
                            .arg(QString::number(m_longitude, 'f', 6))
                            .arg(QString::number(m_latitude, 'f', 6));

    QUrl url(QStringLiteral("https://restapi.amap.com/v3/staticmap"));
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("location"), loc);
    q.addQueryItem(QStringLiteral("zoom"), QString::number(m_staticMapZoom));
    q.addQueryItem(QStringLiteral("size"), QStringLiteral("1024*1024"));
    q.addQueryItem(QStringLiteral("markers"), QStringLiteral("mid,,A:%1").arg(loc));
    q.addQueryItem(QStringLiteral("key"), key);
    url.setQuery(q);

    QString s = url.toString(QUrl::FullyEncoded);
    s += QStringLiteral("&_t=%1").arg(QDateTime::currentMSecsSinceEpoch());
    return s;
}
