#ifndef FILEEXCHANGE_HPP
#define FILEEXCHANGE_HPP

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <functional>

namespace FileExchange {

enum class Previous { Try, Skip };
QString LoadWithBackups(const QString &directory, const QString &filename,
                        const QStringList &filters, Previous previous,
                        const std::function<bool(const QString &)> &read);

bool Replace(const QString &temporary, const QString &target);

QByteArray ReadWhole(const QString &path, bool *ok);

}

#endif
