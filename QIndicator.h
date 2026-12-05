#ifndef QINDICATOR_H
#define QINDICATOR_H

#include <QWidget>
#include <QIcon>
#include <QString>

class QIndicator : public QWidget
{
    Q_OBJECT

    // Свойства виджета
    Q_PROPERTY(Qt::CheckState checkState READ checkState WRITE setCheckState NOTIFY stateChanged)
    Q_PROPERTY(bool tristate READ isTristate WRITE setTristate NOTIFY tristateChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(TextPosition textPosition READ textPosition WRITE setTextPosition NOTIFY textPositionChanged)
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing NOTIFY spacingChanged)
    Q_PROPERTY(int indicatorSize READ indicatorSize WRITE setIndicatorSize NOTIFY indicatorSizeChanged)
    Q_PROPERTY(QIcon checkedIcon READ checkedIcon WRITE setCheckedIcon NOTIFY checkedIconChanged)
    Q_PROPERTY(QIcon uncheckedIcon READ uncheckedIcon WRITE setUncheckedIcon NOTIFY uncheckedIconChanged)
    Q_PROPERTY(QIcon partiallyCheckedIcon READ partiallyCheckedIcon WRITE setPartiallyCheckedIcon NOTIFY partiallyCheckedIconChanged)

public:
    // Позиция текста относительно иконки
    enum class TextPosition {
        Left,    // Текст слева от иконки
        Right,   // Текст справа от иконки
        Top,     // Текст сверху от иконки
        Bottom   // Текст снизу от иконки
    };
    Q_ENUM(TextPosition)

    explicit QIndicator(QWidget *parent = nullptr);
    ~QIndicator() override;

    // Геттеры
    Qt::CheckState checkState() const;
    bool isChecked() const;
    bool isTristate() const;
    QString text() const;
    TextPosition textPosition() const;
    int spacing() const;
    int indicatorSize() const;
    QIcon checkedIcon() const;
    QIcon uncheckedIcon() const;
    QIcon partiallyCheckedIcon() const;

    // Подсказки размера виджета
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    // Управление состоянием (слоты для системы сигналов/слотов)
    void setCheckState(Qt::CheckState state);
    void on();
    void off();
    void change(Qt::CheckState state);
    void change(bool checked);

    // Сеттеры свойств
    void setTristate(bool newTristate);
    void setText(const QString &newText);
    void setTextPosition(TextPosition newPosition);
    void setSpacing(int newSpacing);
    void setIndicatorSize(int newSize);
    void setCheckedIcon(const QIcon &newIcon);
    void setUncheckedIcon(const QIcon &newIcon);
    void setPartiallyCheckedIcon(const QIcon &newIcon);
    void resetIcons();

signals:
    void stateChanged(int state);
    void toggled(bool checked);
    void tristateChanged();
    void textChanged();
    void textPositionChanged();
    void spacingChanged();
    void indicatorSizeChanged();
    void checkedIconChanged();
    void uncheckedIconChanged();
    void partiallyCheckedIconChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    // Отрисовка иконки по умолчанию (глянцевая сфера с хромированным ободом)
    void drawDefaultIcon(QPainter *painter, const QRect &rect, Qt::CheckState state, bool isEnabled) const;

    // Обновление кэша иконки
    void updateCachedIcon();
    void invalidateCache();

    // Вспомогательные методы
    void emitStateSignals();
    void updateLayout();

    // Вычисление размера иконки с учётом явного размера или автозаполнения
    int calculateIconSide(const QRect &contentRect, const QSize &textSize) const;

    // Состояние виджета
    Qt::CheckState m_checkState;
    bool m_tristate;
    QString m_text;
    TextPosition m_textPosition;
    int m_spacing;
    int m_indicatorSize;  // 0 = автозаполнение, >0 = фиксированный размер

    // Иконки состояний
    QIcon m_iconChecked;
    QIcon m_iconUnchecked;
    QIcon m_iconPartiallyChecked;

    // Кэш отрисовки
    mutable QPixmap m_cachedIconPixmap;
    mutable QSize m_cachedIconSize;
    mutable Qt::CheckState m_cachedState;
    mutable bool m_cachedEnabled;
    mutable bool m_cacheValid;

    // Константы
    static constexpr int s_defaultIconSize = 24;  // Размер по умолчанию для sizeHint
    static constexpr int s_minIconSize = 16;      // Минимальный размер иконки
    static constexpr int s_contentMargin = 2;     // Внутренний отступ виджета
};

#endif // QINDICATOR_H