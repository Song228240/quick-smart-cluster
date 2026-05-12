#ifndef APPUTILS_H
#define APPUTILS_H

#include <QObject>
#include <QQuickImageProvider>
#include <opencv2/opencv.hpp>

class AppUtils : public QObject
{
    Q_OBJECT
public:
    explicit AppUtils(QObject *parent = nullptr);


signals:


};

class BlurImageProvider: public QObject, public QQuickImageProvider {
    Q_OBJECT
public:
    explicit BlurImageProvider(QObject* parent = nullptr);

    QImage requestImage(const QString &id, QSize *size, const QSize& requestedSize) override;

    Q_INVOKABLE bool loadImage(const QString &resourceUrl);
    Q_INVOKABLE void setBlurRadius(int radius);

    Q_INVOKABLE QString getBlurImageUrl() const;

signals:
    void imageChanged();  // 图片更新时通知QML
private:
    void processBlur();
    QImage matToQImage(const cv::Mat &mat);  // 格式转换
    cv::Mat qImageToMat(const QImage& image);

    cv::Mat m_originalMat;        // OpenCV原始数据
    cv::Mat m_blurredMat;         // 模糊后数据
    QImage m_cachedImage;         // 缓存的QImage
#ifdef Q_OS_LINUX
    int m_blurRadius = 10;        // 模糊半径
#else
    int m_blurRadius = 10;
#endif
    QString m_currentId;          // 当前图片ID
};

#endif // APPUTILS_H
