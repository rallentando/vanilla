#ifndef FILEOPERATION_HPP
#define FILEOPERATION_HPP

#include <QString>
#include <QStringList>

namespace FileOperation {

struct Reach {
    int files = 0;
    int directories = 0;
    bool trash = false;
};

Reach ReachOf(const QStringList &paths);

bool Remove(const QString &path, QStringList *failed = nullptr);

bool HasTrash(const QStringList &paths);

bool MoveToTrash(const QString &path, quintptr window = 0,
                 QStringList *failed = nullptr, QString *inTrash = nullptr);

bool Copy(const QString &source, const QString &destination,
          QStringList *failed = nullptr);

bool Move(const QString &source, const QString &destination,
          QStringList *failed = nullptr);

bool CanTakeName(const QString &dir, const QString &name);

QString UniqueName(const QString &dir, const QString &name);

}

#endif
