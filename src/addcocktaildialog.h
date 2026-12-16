#ifndef ADDCOCKTAILDIALOG_H
#define ADDCOCKTAILDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>

class QComboBox;
class QLabel;
class QTextEdit;
class QWidget;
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
    QString kind() const;
    QString instructions() const;
    int calories() const;

private:
    QLineEdit *m_nameEdit;
    QLineEdit *m_ingredientsEdit;
    QSpinBox *m_strengthSpin;
    QLineEdit *m_volumeEdit;
    QComboBox *m_kindCombo;
    QTextEdit *m_instructionsEdit;
    QLabel *m_strengthLabel;
    QLabel *m_volumeLabel;
    QLabel *m_caloriesLabel;
    QWidget *m_strengthRow;
    QWidget *m_volumeRow;
    QWidget *m_caloriesRow;
    QSpinBox *m_caloriesSpin;
    DigitFilter *m_volumeFilter;
};

#endif // ADDCOCKTAILDIALOG_H
