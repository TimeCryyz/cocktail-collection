#include "addcocktaildialog.h"

#include "digitfilter.h"

#include <QComboBox>
#include <QDebug>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QTextEdit>
#include <QVBoxLayout>

AddCocktailDialog::AddCocktailDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Добавление рецепта"));
    resize(480, 450);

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

    m_kindCombo = new QComboBox(this);
    m_kindCombo->addItems({QStringLiteral("Коктейль"), QStringLiteral("Блюдо")});
    formLayout->addRow(QStringLiteral("Тип:"), m_kindCombo);

    m_ingredientsEdit = new QLineEdit(this);
    m_ingredientsEdit->setPlaceholderText(QStringLiteral("Ром, мята, лайм…"));
    m_ingredientsEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_ingredientsEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[А-Яа-яЁёA-Za-z0-9 ,.\\-()/']{2,500}$")),
        m_ingredientsEdit));
    formLayout->addRow(QStringLiteral("Ингредиенты:"), m_ingredientsEdit);

    m_instructionsEdit = new QTextEdit(this);
    m_instructionsEdit->setPlaceholderText(QStringLiteral("Опишите способ приготовления…"));
    m_instructionsEdit->setMaximumHeight(100);
    formLayout->addRow(QStringLiteral("Приготовление:"), m_instructionsEdit);

    m_strengthSpin = new QSpinBox(this);
    m_strengthSpin->setRange(0, 100);
    m_strengthSpin->setSuffix(QStringLiteral(" %"));

    m_strengthRow = new QWidget(this);
    auto *spinLayout = new QHBoxLayout(m_strengthRow);
    spinLayout->setContentsMargins(0, 0, 0, 0);
    spinLayout->addWidget(m_strengthSpin);
    spinLayout->addStretch();
    m_strengthLabel = new QLabel(QStringLiteral("Крепость:"), this);
    formLayout->addRow(m_strengthLabel, m_strengthRow);

    // ЛР7: поле объёма принимает только цифры через eventFilter.
    m_volumeEdit = new QLineEdit(this);
    m_volumeEdit->setPlaceholderText(QStringLiteral("Объём, мл (только цифры)"));
    m_volumeEdit->setMaxLength(4);
    m_volumeEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_volumeFilter = new DigitFilter(this);
    m_volumeEdit->installEventFilter(m_volumeFilter);
    m_volumeRow = new QWidget(this);
    auto *volumeLayout = new QHBoxLayout(m_volumeRow);
    volumeLayout->setContentsMargins(0, 0, 0, 0);
    volumeLayout->addWidget(m_volumeEdit);
    m_volumeLabel = new QLabel(QStringLiteral("Объём:"), this);
    formLayout->addRow(m_volumeLabel, m_volumeRow);

    m_caloriesSpin = new QSpinBox(this);
    m_caloriesSpin->setRange(0, 5000);
    m_caloriesSpin->setSuffix(QStringLiteral(" ккал"));
    m_caloriesRow = new QWidget(this);
    auto *caloriesLayout = new QHBoxLayout(m_caloriesRow);
    caloriesLayout->setContentsMargins(0, 0, 0, 0);
    caloriesLayout->addWidget(m_caloriesSpin);
    caloriesLayout->addStretch();
    m_caloriesLabel = new QLabel(QStringLiteral("Калорийность:"), this);
    formLayout->addRow(m_caloriesLabel, m_caloriesRow);
    m_caloriesLabel->setVisible(false);
    m_caloriesRow->setVisible(false);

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

    connect(m_kindCombo, &QComboBox::currentTextChanged, this,
            [this](const QString &kind) {
                const bool cocktail = kind == QStringLiteral("Коктейль");
                m_strengthLabel->setVisible(cocktail);
                m_strengthRow->setVisible(cocktail);
                m_volumeLabel->setVisible(cocktail);
                m_volumeRow->setVisible(cocktail);
                m_caloriesLabel->setVisible(!cocktail);
                m_caloriesRow->setVisible(!cocktail);
                if (!cocktail) {
                    m_strengthSpin->setValue(0);
                    m_volumeEdit->clear();
                } else {
                    m_caloriesSpin->setValue(0);
                }
                adjustSize();
            });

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

QString AddCocktailDialog::kind() const
{
    return m_kindCombo->currentText();
}

QString AddCocktailDialog::instructions() const
{
    return m_instructionsEdit->toPlainText().trimmed();
}

int AddCocktailDialog::calories() const
{
    return m_caloriesSpin->value();
}
