#pragma once
#include <QQuickImageProvider>

class Art : public QQuickImageProvider {
public:
    explicit Art(const QString &uiDir) : QQuickImageProvider(QQuickImageProvider::Image), dir(uiDir) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override;
private:
    QString dir;
};
