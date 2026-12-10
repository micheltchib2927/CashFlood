#ifndef GRAPHIQUEREPARTITION_H
#define GRAPHIQUEREPARTITION_H

#include <QWidget>

// Donut « dépenses (rouge) / revenus (vert) » de la période affichée.
class GraphiqueRepartition : public QWidget
{
    Q_OBJECT

public:
    explicit GraphiqueRepartition(QWidget* parent = nullptr);
    void setDonnees(int depenses, int revenus);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    int m_depenses = 0;
    int m_revenus = 0;
};

#endif // GRAPHIQUEREPARTITION_H
