#include "fileexchange.hpp"

#include <QFile>
#include <QDir>

namespace FileExchange {

QString LoadWithBackups(const QString &directory, const QString &filename,
                        const QStringList &filters, Previous previous,
                        const std::function<bool(const QString &)> &read){
    if(read(directory + filename)) return {};
    if(previous == Previous::Try){
        const QString name = filename + QStringLiteral(".prev");
        if(QFile::exists(directory + name) && read(directory + name)) return name;
    }

    const auto names = QDir(directory).entryList(filters, QDir::NoFilter, QDir::Name | QDir::Reversed);
    for(const QString &name : names){
        if(name.endsWith(filename) && read(directory + name)) return name;
    }
    return {};
}

QByteArray ReadWhole(const QString &path, bool *ok){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)){
        if(ok) *ok = false;
        return QByteArray();
    }
    QByteArray data = file.readAll();
    file.close();
    if(ok) *ok = true;
    return data;
}

bool Replace(const QString &temporary, const QString &target){
    const QString previous = target + QStringLiteral(".prev");

    if(QFile::exists(previous) && !QFile::remove(previous)){
        QFile::remove(temporary);
        return false;
    }

    const bool hadTarget = QFile::exists(target);
    if(hadTarget && !QFile::rename(target, previous)){
        QFile::remove(temporary);
        return false;
    }

    if(!QFile::rename(temporary, target)){
        if(hadTarget) QFile::rename(previous, target);
        QFile::remove(temporary);
        return false;
    }

    if(hadTarget) QFile::remove(previous);
    return true;
}

}
