#ifndef AMAPLOCATIONWEATHERCLIENT_H
#define AMAPLOCATIONWEATHERCLIENT_H

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>

class QNetworkReply;

/*
 * @brief: 使用高德 Web 服务依次请求「逆地理编码 → 实况天气」，并向 QML 暴露文案；静态地图 URL 亦在同处按需拼装。
 * @note: API 文档参见官方「地理/逆地理编码」「天气查询」「静态地图」开发指南；坐标均为 GCJ-02。
 */
class AmapLocationWeatherClient : public QObject
{
    Q_OBJECT

    /*
     * @brief: 纬度（度）；默认天安门演示值，后续可由 GPS 写入。
     */
    Q_PROPERTY(double latitude READ latitude WRITE setLatitude NOTIFY latitudeChanged)

    /*
     * @brief: 经度（度）；高德所有接口参数均为「经度,纬度」顺序。
     */
    Q_PROPERTY(double longitude READ longitude WRITE setLongitude NOTIFY longitudeChanged)

    /*
     * @brief: 逆地理返回的结构化地址一行（formatted_address）。
     */
    Q_PROPERTY(QString formattedAddress READ formattedAddress NOTIFY formattedAddressChanged)

    /*
     * @brief: 行政区 adcode，用于天气接口 city 参数。
     */
    Q_PROPERTY(QString adcode READ adcode NOTIFY adcodeChanged)

    /*
     * @brief: 天气现象文字（如「晴」），来自实况接口 lives[].weather。
     */
    Q_PROPERTY(QString weatherPhenomenon READ weatherPhenomenon NOTIFY weatherPhenomenonChanged)

    /*
     * @brief: 实况气温字符串（带单位），如「26℃」。
     */
    Q_PROPERTY(QString temperatureText READ temperatureText NOTIFY temperatureTextChanged)

    /*
     * @brief: 湿度百分比展示，如「湿度 45%」。
     */
    Q_PROPERTY(QString humidityText READ humidityText NOTIFY humidityTextChanged)

    /*
     * @brief: 风向 + 风力简述，如「北风 ≤3级」。
     */
    Q_PROPERTY(QString windSummary READ windSummary NOTIFY windSummaryChanged)

    /*
     * @brief: 实况发布时间（reporttime），便于对照数据新旧。
     */
    Q_PROPERTY(QString weatherReportTime READ weatherReportTime NOTIFY weatherReportTimeChanged)

    /*
     * @brief: 是否在等待逆地理或天气任意一环的网络响应（用于 QML 显示「加载中」）。
     */
    Q_PROPERTY(bool networkBusy READ networkBusy NOTIFY networkBusyChanged)

    /*
     * @brief: 最后一次逻辑错误提示（Key 未配置、JSON 解析失败、高德返回 status!=1 等）。
     */
    Q_PROPERTY(QString lastErrorMessage READ lastErrorMessage NOTIFY lastErrorMessageChanged)

    /*
     * @brief: 静态地图缩放级别（高德文档 zoom∈[1,17]）；弹窗内 +/- 修改后会 NOTIFY 并用于 staticMapUrl1024()。
     */
    Q_PROPERTY(int staticMapZoom READ staticMapZoom WRITE setStaticMapZoom NOTIFY staticMapZoomChanged)

public:
    explicit AmapLocationWeatherClient(QObject *parent = nullptr);
    ~AmapLocationWeatherClient() override;

    double latitude() const { return m_latitude; }
    void setLatitude(double v);

    double longitude() const { return m_longitude; }
    void setLongitude(double v);

    QString formattedAddress() const { return m_formattedAddress; }
    QString adcode() const { return m_adcode; }
    QString weatherPhenomenon() const { return m_weatherPhenomenon; }
    QString temperatureText() const { return m_temperatureText; }
    QString humidityText() const { return m_humidityText; }
    QString windSummary() const { return m_windSummary; }
    QString weatherReportTime() const { return m_weatherReportTime; }
    bool networkBusy() const { return m_networkBusy; }
    QString lastErrorMessage() const { return m_lastErrorMessage; }
    int staticMapZoom() const { return m_staticMapZoom; }
    void setStaticMapZoom(int z);

    /*
     * @brief: 根据当前 latitude/longitude 拉逆地理，成功后用 adcode 拉实况天气。
     * @retval: 无（异步）；结果通过属性 NOTIFY 回到 QML。
     */
    Q_INVOKABLE void refreshLocationAndWeather();

    /*
     * @brief: 一次性写入纬度、经度并触发 refreshLocationAndWeather（避免 QML 分别赋值 latitude/longitude 造成两次请求）。
     * @param: latitude — 纬度（度）；longitude — 经度（度）。
     * @retval: 无。
     */
    Q_INVOKABLE void applyCoordinatesAndRefresh(double latitude, double longitude);

    /*
     * @brief: 按高德静态地图服务拼装 1024×1024 的请求 URL（中心点与标注均为当前经纬度；zoom 取自 staticMapZoom）。
     * @retval: 合法 HTTPS URL；若 Key 未配置则返回空字符串。
     */
    Q_INVOKABLE QString staticMapUrl1024() const;

signals:
    void latitudeChanged();
    void longitudeChanged();
    void formattedAddressChanged();
    void adcodeChanged();
    void weatherPhenomenonChanged();
    void temperatureTextChanged();
    void humidityTextChanged();
    void windSummaryChanged();
    void weatherReportTimeChanged();
    void networkBusyChanged();
    void lastErrorMessageChanged();
    void staticMapZoomChanged();

private slots:
    void onRegeoFinished();
    void onWeatherFinished();

private:
    /*
     * @brief: 读取你在源码中填写的高德 Key；若为空则读环境变量 QSC_AMAP_WEB_KEY。
     * @retval: Key 字符串，可能为空。
     */
    QString resolvedApiKey() const;

    void setNetworkBusy(bool busy);
    void setLastError(const QString &msg);

    void beginRegeoRequest();
    void beginWeatherRequest(const QString &cityAdcode);

    void clearWeatherFields();
    void abortActiveReplies();

    QNetworkAccessManager m_nam;

    double m_latitude = 39.9042;
    double m_longitude = 116.4074;

    QString m_formattedAddress;
    QString m_adcode;

    QString m_weatherPhenomenon;
    QString m_temperatureText;
    QString m_humidityText;
    QString m_windSummary;
    QString m_weatherReportTime;

    bool m_networkBusy = false;
    QString m_lastErrorMessage;

    int m_staticMapZoom = 15;

    QNetworkReply *m_regeoReply = nullptr;
    QNetworkReply *m_weatherReply = nullptr;
};

#endif // AMAPLOCATIONWEATHERCLIENT_H
