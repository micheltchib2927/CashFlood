#ifndef PALETTE_H
#define PALETTE_H
#include <QString>
#include <QStringList>

namespace Palette {
    QStringList couleurs();
    QString defaut();
    QString suivante(int user_id);
    QString depense();
    QString revenu();
}

#endif // PALETTE_H
