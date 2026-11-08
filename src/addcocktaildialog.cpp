#include "addcocktaildialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>

AddCocktailDialog::AddCocktailDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Добавление коктейля");
    resize(400, 250);

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 20, 20, 20);
    rootLayout->setSpacing(15);

    QLabel *title = new QLabel("<b>Новый рецепт</b>", this);
    rootLayout->addWidget(title);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(10);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("Например: Мохито");
    m_nameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    formLayout->addRow("Название:", m_nameEdit);

    m_ingredientsEdit = new QLineEdit(this);
    m_ingredientsEdit->setPlaceholderText("Ром, мята, лайм...");
    m_ingredientsEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    formLayout->addRow("Ингредиенты:", m_ingredientsEdit);

    m_strengthSpin = new QSpinBox(this);
    m_strengthSpin->setRange(0, 100);
    m_strengthSpin->setSuffix(" %");

    QHBoxLayout *spinLayout = new QHBoxLayout();
    spinLayout->setContentsMargins(0, 0, 0, 0);
    spinLayout->addWidget(m_strengthSpin);
    spinLayout->addStretch();

    formLayout->addRow("Крепость:", spinLayout);
    rootLayout->addLayout(formLayout);

    rootLayout->addStretch();

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *btnOk = new QPushButton("Добавить", this);
    QPushButton *btnCancel = new QPushButton("Отмена", this);

    buttonLayout->addStretch();
    buttonLayout->addWidget(btnOk);
    buttonLayout->addWidget(btnCancel);

    rootLayout->addLayout(buttonLayout);

    connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

QString AddCocktailDialog::name() const { return m_nameEdit->text(); }
QString AddCocktailDialog::ingredients() const { return m_ingredientsEdit->text(); }
int AddCocktailDialog::strength() const { return m_strengthSpin->value(); }