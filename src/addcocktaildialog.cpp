#include "addcocktaildialog.h"

#include "digitfilter.h"

#include <QDebug>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

AddCocktailDialog::AddCocktailDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Добавление коктейля"));
    resize(420, 290);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 20, 20, 20);
    rootLayout->setSpacing(15);

    auto *title = new QLabel(QStringLiteral("<b>Новый рецепт</b>"), this);
    rootLayout->addWidget(title);

    auto *formLayout = new QFormLayout();
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(10);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("Например: Мохито"));
    m_nameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_nameEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[А-Яа-яЁёA-Za-z0-9][А-Яа-яЁёA-Za-z0-9 \\-']{1,59}$")),
        m_nameEdit));
    formLayout->addRow(QStringLiteral("Название:"), m_nameEdit);

    m_ingredientsEdit = new QLineEdit(this);
    m_ingredientsEdit->setPlaceholderText(QStringLiteral("Ром, мята, лайм…"));
    m_ingredientsEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_ingredientsEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[А-Яа-яЁёA-Za-z0-9 ,.\\-()/']{2,200}$")),
        m_ingredientsEdit));
    formLayout->addRow(QStringLiteral("Ингредиенты:"), m_ingredientsEdit);

    m_strengthSpin = new QSpinBox(this);
    m_strengthSpin->setRange(0, 100);
    m_strengthSpin->setSuffix(QStringLiteral(" %"));

    auto *spinLayout = new QHBoxLayout();
    spinLayout->setContentsMargins(0, 0, 0, 0);
    spinLayout->addWidget(m_strengthSpin);
    spinLayout->addStretch();
    formLayout->addRow(QStringLiteral("Крепость:"), spinLayout);

    // ЛР7: поле объёма принимает только цифры через eventFilter.
    m_volumeEdit = new QLineEdit(this);
    m_volumeEdit->setPlaceholderText(QStringLiteral("Объём, мл (только цифры)"));
    m_volumeEdit->setMaxLength(4);
    m_volumeEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_volumeFilter = new DigitFilter(this);
    m_volumeEdit->installEventFilter(m_volumeFilter);
    formLayout->addRow(QStringLiteral("Объём:"), m_volumeEdit);

    rootLayout->addLayout(formLayout);
    rootLayout->addStretch();

    auto *buttonLayout = new QHBoxLayout();
    auto *btnOk = new QPushButton(QStringLiteral("Добавить"), this);
    auto *btnCancel = new QPushButton(QStringLiteral("Отмена"), this);
    buttonLayout->addStretch();
    buttonLayout->addWidget(btnOk);
    buttonLayout->addWidget(btnCancel);
    rootLayout->addLayout(buttonLayout);

    connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    // ЛР15: отклонённый ввод попадает в журнал приложения.
    connect(m_nameEdit, &QLineEdit::inputRejected, this, [] {
        qWarning() << "Отклонён ввод в поле «Название»";
    });
    connect(m_ingredientsEdit, &QLineEdit::inputRejected, this, [] {
        qWarning() << "Отклонён ввод в поле «Ингредиенты»";
    });
    connect(m_volumeEdit, &QLineEdit::inputRejected, this, [] {
        qWarning() << "Отклонён ввод в поле «Объём»";
    });
}

QString AddCocktailDialog::name() const
{
    return m_nameEdit->text();
}

QString AddCocktailDialog::ingredients() const
{
    return m_ingredientsEdit->text();
}

int AddCocktailDialog::strength() const
{
    return m_strengthSpin->value();
}

int AddCocktailDialog::volume() const
{
    return m_volumeEdit->text().toInt();
}
