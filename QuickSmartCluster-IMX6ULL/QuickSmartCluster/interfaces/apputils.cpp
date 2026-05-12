#include "apputils.h"
#include <QDebug>

AppUtils::AppUtils(QObject *parent)
    : QObject{parent}
{

}

BlurImageProvider::BlurImageProvider(QObject *parent) :
    QObject(parent),
    QQuickImageProvider(QQuickImageProvider::Image)
{
    qDebug() << "OpenCV version:" << CV_VERSION;
#ifdef Q_OS_LINUX
    qDebug() << "linux platform";
    m_blurRadius = 30;
#endif
}

QImage BlurImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    Q_UNUSED(id)

    if (m_cachedImage.isNull()) {
        return QImage();
    }

    if (size) {
        *size = m_cachedImage.size();
    }

    if (requestedSize.isValid() && !requestedSize.isEmpty()) {
        return m_cachedImage.scaled(requestedSize.width(), requestedSize.height(),
                                    Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return m_cachedImage;
}

bool BlurImageProvider::loadImage(const QString &resourceUrl)
{
    QString filePath = resourceUrl;

    if (resourceUrl.startsWith("qrc:/")) {
        filePath = ":" + resourceUrl.mid(4);
    }
    else if (resourceUrl.startsWith("file://")) {
        filePath = resourceUrl.mid(7);
    }

    QImage image(filePath);
    if (image.isNull()) {
        qDebug() << "ERROR: Failed to load image from" << filePath;
        return false;
    }
    qDebug() << "Image loaded successfully. Format:" << image.format()
             << "Size:" << image.size();
    m_originalMat = qImageToMat(image);
    if (m_originalMat.empty()) {
        qDebug() << "ERROR: qImageToMat failed!";
        return false;
    }
    qDebug() << "Converted to cv::Mat successfully. Size:";
    m_currentId = QString::number(qHash(resourceUrl + QString::number(m_blurRadius)));
    processBlur();
    qDebug() << "Blur processing completed. Cached image null?" << m_cachedImage.isNull();
    return true;

}

void BlurImageProvider::setBlurRadius(int radius)
{
    m_blurRadius = radius;
}

QString BlurImageProvider::getBlurImageUrl() const
{
    if ( m_cachedImage.isNull()) {
        return "";
    }
    // 返回 image://blur/ + id，id变化会强制刷新
    return "image://blur/" + m_currentId;
}

void BlurImageProvider::processBlur()
{
    if (m_originalMat.empty()) {
        qDebug() << "processBlur: originalMat is empty!";
        return;
    }
    int ksize = m_blurRadius * 2 + 1;
    qDebug() << "Applying GaussianBlur with ksize =" << ksize;
    if (m_blurRadius <= 0) {
        m_blurredMat = m_originalMat.clone();
    } else {
        cv::GaussianBlur(m_originalMat, m_blurredMat, cv::Size(ksize, ksize), 0);
    }
    qDebug() << "GaussianBlur completed. blurredMat empty?" << m_blurredMat.empty();
    m_cachedImage = matToQImage(m_blurredMat);
    qDebug() << "matToQImage completed. cachedImage null?" << m_cachedImage.isNull();

}

QImage BlurImageProvider::matToQImage(const cv::Mat &mat)
{
    switch (mat.type()) {
    case CV_8UC3:
        // BGR → RGB，不做 rgbSwapped()，用 cvtColor
        {
            cv::Mat rgb;
            cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
            return QImage(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888).copy();
        }
    case CV_8UC4:
        {
            cv::Mat rgba;
            cv::cvtColor(mat, rgba, cv::COLOR_BGRA2RGBA);
            return QImage(rgba.data, rgba.cols, rgba.rows, rgba.step, QImage::Format_ARGB32).copy();
        }
    case CV_8UC1:
        return QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8).copy();
    default:
        return QImage();
    }
}
cv::Mat BlurImageProvider::qImageToMat(const QImage &image)
{
    switch (image.format()) {
    case QImage::Format_RGB888:
        // RGB → BGR，让 OpenCV 正确识别
        {
            cv::Mat mat(image.height(), image.width(), CV_8UC3,
                       const_cast<uchar*>(image.bits()), image.bytesPerLine());
            cv::Mat bgr;
            cv::cvtColor(mat, bgr, cv::COLOR_RGB2BGR);
            return bgr;
        }
    case QImage::Format_ARGB32:
    case QImage::Format_RGB32:
        {
            cv::Mat mat(image.height(), image.width(), CV_8UC4,
                       const_cast<uchar*>(image.bits()), image.bytesPerLine());
            cv::Mat bgr;
            cv::cvtColor(mat, bgr, cv::COLOR_RGBA2BGR);
            return bgr;
        }
    case QImage::Format_Grayscale8:
        return cv::Mat(image.height(), image.width(), CV_8UC1,
                      const_cast<uchar*>(image.bits()), image.bytesPerLine());
    case QImage::Format_ARGB32_Premultiplied: {
        QImage unPremulImage = image.convertToFormat(QImage::Format_ARGB32);
        cv::Mat mat(unPremulImage.height(), unPremulImage.width(), CV_8UC4,
                    const_cast<uchar*>(unPremulImage.bits()), unPremulImage.bytesPerLine());
//        cv::cvtColor(mat, bgr, cv::COLOR_BGRA2BGR);
        return mat.clone();
    }
    default:
        QImage converted = image.convertToFormat(QImage::Format_RGB888);
        cv::Mat mat(converted.height(), converted.width(), CV_8UC3,
                   const_cast<uchar*>(converted.bits()), converted.bytesPerLine());
        cv::Mat bgr;
        cv::cvtColor(mat, bgr, cv::COLOR_RGB2BGR);
        return bgr.clone();
    }
}
