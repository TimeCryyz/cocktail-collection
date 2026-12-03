#ifndef ADDCOCKTAILDIALOG_H
#define ADDCOCKTAILDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>

class DigitFilter;

class AddCocktailDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddCocktailDialog(QWidget *parent = nullptr);

    QString name() const;
    QString ingredients() const;
    int strength() const;
    int volume() const;

private:
    QLineEdit *m_nameEdit;
    QLineEdit *m_ingredientsEdit;
    QSpinBox *m_strengthSpin;
    QLineEdit *m_volumeEdit;
    DigitFilter *m_volumeFilter;
};

#endif // ADDCOCKTAILDIALOG_H
