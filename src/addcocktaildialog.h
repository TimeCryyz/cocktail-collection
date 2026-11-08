#ifndef ADDCOCKTAILDIALOG_H
#define ADDCOCKTAILDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>

class AddCocktailDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddCocktailDialog(QWidget *parent = nullptr);

    QString name() const;
    QString ingredients() const;
    int strength() const;

private:
    QLineEdit *m_nameEdit;
    QLineEdit *m_ingredientsEdit;
    QSpinBox *m_strengthSpin;
};

#endif // ADDCOCKTAILDIALOG_H