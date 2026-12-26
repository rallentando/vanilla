#include "switch.hpp"

#include "mediatype.hpp"

#include <QImageReader>
#include <QMimeDatabase>
#include <QMimeType>
#include <QSet>

namespace MediaType {

    namespace {

        bool IsMediaContainerName(const QString &mimeName){
            return mimeName == QStringLiteral("application/ogg")
                || mimeName == QStringLiteral("application/x-ogg")
                || mimeName == QStringLiteral("application/mxf")
                || mimeName == QStringLiteral("application/x-matroska")
                || mimeName == QStringLiteral("application/vnd.rn-realmedia")
                || mimeName == QStringLiteral("application/vnd.ms-asf");
        }
    }

    Kind KindOfMimeName(const QString &mimeName){
        if(mimeName.startsWith(QStringLiteral("image/"))) return Image;
        if(mimeName.startsWith(QStringLiteral("audio/"))) return Audio;
        if(mimeName.startsWith(QStringLiteral("video/"))) return Video;
        if(IsMediaContainerName(mimeName)) return Video;
        return NotMedia;
    }

    QString MimeNameOfPath(const QString &path){
        static QMimeDatabase db;
        return db.mimeTypeForFile(path, QMimeDatabase::MatchExtension).name();
    }

    bool IsDecodableImage(const QString &path){
        if(path.endsWith(QStringLiteral("#"))) return false;

        static const QSet<QByteArray> formats = [](){
            QSet<QByteArray> set;
            foreach(const QByteArray &format, QImageReader::supportedImageFormats())
                set.insert(format);
            return set;
        }();

        QImageReader reader(path);
        return formats.contains(reader.format());
    }

    bool IsPdf(const QString &path){
        return MimeNameOfPath(path) == QStringLiteral("application/pdf");
    }

    QImage Thumbnail(const QString &path, const QSize &size){
        QImageReader reader(path);
        if(IsPdf(path)){
            reader.setBackgroundColor(Qt::white);
            const QSize page = reader.size();
            if(!page.isEmpty())
                reader.setScaledSize(page.scaled(size, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
        }
        const QImage image = reader.read();
        if(image.isNull()) return image;
        return image.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    QImage TrimFileIcon(const QImage &jumbo){
        const QImage image = jumbo.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        int side = 0;
        for(int y = 0; y < image.height(); y++){
            const QRgb *line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
            for(int x = 0; x < image.width(); x++)
                if(qAlpha(line[x])) side = qMax(side, qMax(x, y) + 1);
        }
        if(side == 0 || side > qMin(image.width(), image.height()) / 2) return image;
        return image.copy(0, 0, side, side);
    }

    Kind KindOfPath(const QString &path){
        if(IsPdf(path)) return NotMedia;

        if(IsDecodableImage(path)) return Image;

        Kind kind = KindOfMimeName(MimeNameOfPath(path));

        if(kind == Image) return NotMedia;

        return kind;
    }

    bool IsImage(const QString &path){ return KindOfPath(path) == Image;}
    bool IsAudio(const QString &path){ return KindOfPath(path) == Audio;}
    bool IsVideo(const QString &path){ return KindOfPath(path) == Video;}

    bool IsMedia(const QString &path){ return KindOfPath(path) != NotMedia;}
}
