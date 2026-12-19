#ifndef SOURCETEXT_HPP
#define SOURCETEXT_HPP

#include <QFile>
#include <QString>

inline QString SourceFile(const QString &relative){
    QFile file(QStringLiteral(VANILLA_SOURCE_DIR) + relative);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
    return QString::fromUtf8(file.readAll());
}

inline QString BodyOf(const QString &source, const QString &signature){
    const int at = source.indexOf(signature);
    if(at == -1) return QString();
    int depth = 0;
    for(int i = source.indexOf(QLatin1Char('{'), at); i < source.length(); i++){
        if(source.at(i) == QLatin1Char('{')) depth++;
        else if(source.at(i) == QLatin1Char('}')){
            depth--;
            if(!depth) return source.mid(at, i - at + 1);
        }
    }
    return QString();
}

#endif
