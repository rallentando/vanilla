#ifndef MEDIATYPE_HPP
#define MEDIATYPE_HPP

#include "switch.hpp"

#include <QImage>
#include <QString>

namespace MediaType {

    enum Kind {
        NotMedia,
        Image,
        Audio,
        Video,
    };

    Kind KindOfMimeName(const QString &mimeName);

    QString MimeNameOfPath(const QString &path);

    bool IsDecodableImage(const QString &path);

    bool IsPdf(const QString &path);

    QImage Thumbnail(const QString &path, const QSize &size);

    const int FileIconSize = 256;
    QImage TrimFileIcon(const QImage &jumbo);

    Kind KindOfPath(const QString &path);

    bool IsImage(const QString &path);
    bool IsAudio(const QString &path);
    bool IsVideo(const QString &path);
    bool IsMedia(const QString &path);
}

#endif
