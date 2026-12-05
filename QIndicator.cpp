#include "qindicator.h"

#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QPalette>
#include <QEvent>
#include <QResizeEvent>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QConicalGradient>

QIndicator::QIndicator(QWidget *parent)
    : QWidget(parent)
    , m_checkState(Qt::Unchecked)
    , m_tristate(false)
    , m_textPosition(TextPosition::Right)
    , m_spacing(5)
    , m_indicatorSize(0)  // 0 = автозаполнение
    , m_cachedState(Qt::Unchecked)
    , m_cachedEnabled(true)
    , m_cacheValid(false)
{
    setFocusPolicy(Qt::NoFocus);
}

QIndicator::~QIndicator() = default;

Qt::CheckState QIndicator::checkState() const
{
    return m_checkState;
}

void QIndicator::setCheckState(Qt::CheckState state)
{
    // Если tristate отключён, игнорируем промежуточное состояние
    if (!m_tristate && state == Qt::PartiallyChecked) {
        return;
    }
    if (m_checkState == state) {
        return;
    }
    m_checkState = state;
    invalidateCache();  // Состояние изменилось — кэш недействителен
    emitStateSignals();
    update();
}

void QIndicator::on()
{
    setCheckState(Qt::Checked);
}

void QIndicator::off()
{
    setCheckState(Qt::Unchecked);
}

void QIndicator::change(Qt::CheckState state)
{
    setCheckState(state);
}

void QIndicator::change(bool checked)
{
    setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

bool QIndicator::isChecked() const
{
    return m_checkState == Qt::Checked;
}

bool QIndicator::isTristate() const
{
    return m_tristate;
}

void QIndicator::setTristate(bool newTristate)
{
    if (m_tristate == newTristate) {
        return;
    }
    m_tristate = newTristate;
    // Если tristate отключён и текущее состояние — промежуточное, сбрасываем
    if (!m_tristate && m_checkState == Qt::PartiallyChecked) {
        m_checkState = Qt::Unchecked;
        invalidateCache();
        emitStateSignals();
    }
    emit tristateChanged();
    update();
}

QString QIndicator::text() const
{
    return m_text;
}

void QIndicator::setText(const QString &newText)
{
    if (m_text == newText) {
        return;
    }
    m_text = newText;
    emit textChanged();
    updateLayout();
}

QIndicator::TextPosition QIndicator::textPosition() const
{
    return m_textPosition;
}

void QIndicator::setTextPosition(TextPosition newPosition)
{
    if (m_textPosition == newPosition) {
        return;
    }
    m_textPosition = newPosition;
    emit textPositionChanged();
    updateLayout();
}

int QIndicator::spacing() const
{
    return m_spacing;
}

void QIndicator::setSpacing(int newSpacing)
{
    if (m_spacing == newSpacing) {
        return;
    }
    m_spacing = qMax(0, newSpacing);
    emit spacingChanged();
    updateLayout();
}

int QIndicator::indicatorSize() const
{
    return m_indicatorSize;
}

void QIndicator::setIndicatorSize(int newSize)
{
    if (m_indicatorSize == newSize) {
        return;
    }
    m_indicatorSize = qMax(0, newSize);
    emit indicatorSizeChanged();
    invalidateCache();
    updateLayout();
}

QIcon QIndicator::checkedIcon() const
{
    return m_iconChecked;
}

void QIndicator::setCheckedIcon(const QIcon &newIcon)
{
    m_iconChecked = newIcon;
    emit checkedIconChanged();
    invalidateCache();
    update();
}

QIcon QIndicator::uncheckedIcon() const
{
    return m_iconUnchecked;
}

void QIndicator::setUncheckedIcon(const QIcon &newIcon)
{
    m_iconUnchecked = newIcon;
    emit uncheckedIconChanged();
    invalidateCache();
    update();
}

QIcon QIndicator::partiallyCheckedIcon() const
{
    return m_iconPartiallyChecked;
}

void QIndicator::setPartiallyCheckedIcon(const QIcon &newIcon)
{
    m_iconPartiallyChecked = newIcon;
    emit partiallyCheckedIconChanged();
    invalidateCache();
    update();
}

void QIndicator::resetIcons()
{
    m_iconChecked = QIcon();
    m_iconUnchecked = QIcon();
    m_iconPartiallyChecked = QIcon();
    invalidateCache();
    update();
}

QSize QIndicator::sizeHint() const
{
    QFontMetrics fm(font());
    QSize textSize = fm.boundingRect(m_text).size();
    bool hasText = !m_text.isEmpty();
    int spacing = hasText ? m_spacing : 0;
    int iconSize = m_indicatorSize > 0 ? m_indicatorSize : s_defaultIconSize;

    if (m_textPosition == TextPosition::Left || m_textPosition == TextPosition::Right) {
        return QSize(iconSize + spacing + textSize.width(),
                     qMax(iconSize, textSize.height()) + 2 * s_contentMargin);
    } else {
        return QSize(qMax(iconSize, textSize.width()) + 2 * s_contentMargin,
                     iconSize + spacing + textSize.height());
    }
}

QSize QIndicator::minimumSizeHint() const
{
    QFontMetrics fm(font());
    QSize textSize = fm.boundingRect(m_text).size();
    bool hasText = !m_text.isEmpty();
    int spacing = hasText ? m_spacing : 0;
    int iconSize = m_indicatorSize > 0 ? m_indicatorSize : s_minIconSize;

    if (m_textPosition == TextPosition::Left || m_textPosition == TextPosition::Right) {
        return QSize(iconSize + spacing + textSize.width(),
                     qMax(iconSize, textSize.height()) + 2 * s_contentMargin);
    } else {
        return QSize(qMax(iconSize, textSize.width()) + 2 * s_contentMargin,
                     iconSize + spacing + textSize.height());
    }
}

void QIndicator::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    bool isEnabled = isEnabledTo(this);
    QPalette pal = palette();
    QPalette::ColorGroup cg = isEnabled ? QPalette::Normal : QPalette::Disabled;
    QColor textColor = pal.color(cg, QPalette::WindowText);

    QRect contentRect = rect().adjusted(s_contentMargin, s_contentMargin,
                                        -s_contentMargin, -s_contentMargin);

    QRect iconRect;
    QRect textRect;

    if (m_text.isEmpty()) {
        // Если текста нет, иконка центрируется и занимает максимум места
        int iconSide = calculateIconSide(contentRect, QSize());
        iconRect = QRect(contentRect.left() + (contentRect.width() - iconSide) / 2,
                         contentRect.top() + (contentRect.height() - iconSide) / 2,
                         iconSide, iconSide);
        textRect = QRect();
    } else {
        // Если текст есть, рассчитываем позиции в зависимости от TextPosition
        QFontMetrics fm(font());
        QSize textSize = fm.boundingRect(m_text).size();
        int iconSide = calculateIconSide(contentRect, textSize);

        if (m_textPosition == TextPosition::Right) {
            iconRect = QRect(contentRect.left(),
                             contentRect.top() + (contentRect.height() - iconSide) / 2,
                             iconSide, iconSide);
            textRect = QRect(iconRect.right() + m_spacing,
                             contentRect.top(),
                             contentRect.right() - iconRect.right() - m_spacing,
                             contentRect.height());
        } else if (m_textPosition == TextPosition::Left) {
            textRect = QRect(contentRect.left(),
                             contentRect.top(),
                             contentRect.width() - iconSide - m_spacing,
                             contentRect.height());
            iconRect = QRect(textRect.right() + m_spacing,
                             contentRect.top() + (contentRect.height() - iconSide) / 2,
                             iconSide, iconSide);
        } else if (m_textPosition == TextPosition::Bottom) {
            iconRect = QRect(contentRect.left() + (contentRect.width() - iconSide) / 2,
                             contentRect.top(),
                             iconSide, iconSide);
            textRect = QRect(contentRect.left(),
                             iconRect.bottom() + m_spacing,
                             contentRect.width(),
                             contentRect.bottom() - iconRect.bottom() - m_spacing);
        } else { // Top
            textRect = QRect(contentRect.left(),
                             contentRect.top(),
                             contentRect.width(),
                             contentRect.height() - iconSide - m_spacing);
            iconRect = QRect(contentRect.left() + (contentRect.width() - iconSide) / 2,
                             textRect.bottom() + m_spacing,
                             iconSide, iconSide);
        }
    }

    // Обновляем кэш иконки при необходимости
    updateCachedIcon();

    // Рисуем иконку из кэша
    if (!m_cachedIconPixmap.isNull()) {
        painter.drawPixmap(iconRect, m_cachedIconPixmap);
    }

    // Рисуем текст (если он есть)
    if (!m_text.isEmpty()) {
        painter.setPen(textColor);
        painter.setFont(font());

        Qt::Alignment textAlign;
        if (m_textPosition == TextPosition::Right) {
            textAlign = Qt::AlignVCenter | Qt::AlignLeft;
        } else if (m_textPosition == TextPosition::Left) {
            textAlign = Qt::AlignVCenter | Qt::AlignRight;
        } else if (m_textPosition == TextPosition::Bottom) {
            textAlign = Qt::AlignHCenter | Qt::AlignTop;
        } else { // Top
            textAlign = Qt::AlignHCenter | Qt::AlignBottom;
        }
        painter.drawText(textRect, textAlign, m_text);
    }
}

void QIndicator::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::EnabledChange) {
        invalidateCache();  // Состояние enabled изменилось — кэш недействителен
        update();
    }
    QWidget::changeEvent(event);
}

void QIndicator::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    invalidateCache();  // Размер изменился — кэш недействителен
}

void QIndicator::drawDefaultIcon(QPainter *painter, const QRect &rect, Qt::CheckState state, bool isEnabled) const
{
    // Добавляем отступ для компенсации толщины пера (иначе края обрезаются)
    const qreal side = qMin(rect.width(), rect.height());
    const qreal padding = qMax(2.0, side * 0.08);  // Отступ: минимум 2px или 8% от размера

    const QRectF drawRect = QRectF(rect).adjusted(padding, padding, -padding, -padding);
    const QPointF center = drawRect.center();
    const qreal outerR  = drawRect.width() / 2.0;
    const qreal ringW   = outerR * 0.18;
    const qreal sphereR = outerR - ringW;

    // Лямбда для приглушения цвета в состоянии disabled
    auto dim = [isEnabled](QColor c) -> QColor {
        if (isEnabled) return c;
        c.setHsv(c.hue(),
                 qMax(0, int(c.saturation() * 0.30)),
                 qMax(0, int(c.value() * 0.80)));
        return c;
    };

    // Хромированное кольцо (конический градиент имитирует отражения металла)
    QConicalGradient chrome(center, 270.0);
    const QColor cLight = dim(QColor(245, 245, 250));
    const QColor cMid   = dim(QColor(150, 150, 160));
    const QColor cDark  = dim(QColor(35, 35, 40));
    chrome.setColorAt(0.00, cLight);
    chrome.setColorAt(0.13, cMid);
    chrome.setColorAt(0.26, cDark);
    chrome.setColorAt(0.40, cMid);
    chrome.setColorAt(0.52, cLight);
    chrome.setColorAt(0.66, cMid);
    chrome.setColorAt(0.78, cDark);
    chrome.setColorAt(0.90, cMid);
    chrome.setColorAt(1.00, cLight);

    painter->setPen(Qt::NoPen);
    painter->setBrush(chrome);
    painter->drawEllipse(center, outerR, outerR);

    // Тонкий тёмный внешний кант
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(dim(QColor(20, 20, 25)), qMax(1.0, outerR * 0.05)));
    painter->drawEllipse(center, outerR, outerR);

    // Тень под сферой (создаёт эффект углубления)
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(10, 10, 12, isEnabled ? 140 : 70));
    painter->drawEllipse(center, sphereR + ringW * 0.18, sphereR + ringW * 0.18);

    // Цвет сферы в зависимости от состояния
    QColor hi, mid, lo;
    switch (state) {
    case Qt::Checked:            // Включено — зелёный
        hi = QColor(190, 255, 195);
        mid = QColor(40, 200, 70);
        lo  = QColor(0, 110, 30);
        break;
    case Qt::PartiallyChecked:   // Промежуточное — янтарный
        hi = QColor(255, 235, 160);
        mid = QColor(255, 170, 40);
        lo  = QColor(190, 105, 0);
        break;
    default:                     // Выключено — серый
        hi = QColor(210, 210, 210);
        mid = QColor(130, 130, 130);
        lo  = QColor(70, 70, 70);
        break;
    }
    hi = dim(hi); mid = dim(mid); lo = dim(lo);

    // Радиальный градиент со смещённым вверх фокусом = объёмная сфера с бликом
    QRadialGradient sphere(center + QPointF(0, -sphereR * 0.35),
                           sphereR * 1.35,
                           center + QPointF(0, -sphereR * 0.40));
    sphere.setColorAt(0.00, hi);
    sphere.setColorAt(0.55, mid);
    sphere.setColorAt(1.00, lo);

    painter->setPen(Qt::NoPen);
    painter->setBrush(sphere);
    painter->drawEllipse(center, sphereR, sphereR);

    // Глянцевый блик-овал в верхней части сферы
    const QRectF glint(center.x() - sphereR * 0.62,
                       center.y() - sphereR * 0.88,
                       sphereR * 1.24,
                       sphereR * 0.72);
    QLinearGradient gg(glint.topLeft(), glint.bottomLeft());
    gg.setColorAt(0.0, QColor(255, 255, 255, isEnabled ? 200 : 90));
    gg.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->setBrush(gg);
    painter->drawEllipse(glint);
}

void QIndicator::updateCachedIcon()
{
    // Вычисляем текущий размер иконки
    QRect contentRect = rect().adjusted(s_contentMargin, s_contentMargin,
                                        -s_contentMargin, -s_contentMargin);
    QSize textSize = m_text.isEmpty() ? QSize() : QFontMetrics(font()).boundingRect(m_text).size();
    int iconSide = calculateIconSide(contentRect, textSize);
    QSize currentIconSize(iconSide, iconSide);

    // Проверяем, нужно ли перерисовать кэш
    if (m_cacheValid && m_cachedIconSize == currentIconSize &&
        m_cachedState == m_checkState && m_cachedEnabled == isEnabled()) {
        return;
    }

    // Определяем текущую иконку
    QIcon currentIcon;
    if (m_checkState == Qt::Checked) currentIcon = m_iconChecked;
    else if (m_checkState == Qt::PartiallyChecked) currentIcon = m_iconPartiallyChecked;
    else currentIcon = m_iconUnchecked;

    bool isEnabled = isEnabledTo(this);

    if (!currentIcon.isNull()) {
        // Если задан пользовательский QIcon, используем его
        m_cachedIconPixmap = currentIcon.pixmap(currentIconSize,
                                                isEnabled ? QIcon::Normal : QIcon::Disabled);
    } else {
        // Иначе рисуем иконку по умолчанию с запасом по краям для компенсации пера
        const int cachePadding = qMax(3, int(iconSide * 0.1));  // Запас 10% или минимум 3px
        const QSize cacheSize = currentIconSize + QSize(cachePadding * 2, cachePadding * 2);

        m_cachedIconPixmap = QPixmap(cacheSize);
        m_cachedIconPixmap.setDevicePixelRatio(devicePixelRatioF());
        m_cachedIconPixmap.fill(Qt::transparent);

        QPainter painter(&m_cachedIconPixmap);
        painter.setRenderHint(QPainter::Antialiasing);

        // Рисуем в центре pixmap с отступом
        QRect drawRect(cachePadding, cachePadding, iconSide, iconSide);
        drawDefaultIcon(&painter, drawRect, m_checkState, isEnabled);
        painter.end();
    }

    // Сохраняем параметры кэша
    m_cachedIconSize = currentIconSize;
    m_cachedState = m_checkState;
    m_cachedEnabled = isEnabled;
    m_cacheValid = true;
}

void QIndicator::invalidateCache()
{
    m_cacheValid = false;
    m_cachedIconPixmap = QPixmap();
}

int QIndicator::calculateIconSide(const QRect &contentRect, const QSize &textSize) const
{
    // Если задан явный размер, используем его
    if (m_indicatorSize > 0) {
        return qBound(s_minIconSize, m_indicatorSize,
                      qMin(contentRect.width(), contentRect.height()));
    }

    // Иначе вычисляем автозаполнение
    if (m_text.isEmpty()) {
        // Без текста иконка занимает максимум места
        return qBound(s_minIconSize, qMin(contentRect.width(), contentRect.height()),
                      qMax(contentRect.width(), contentRect.height()));
    }

    // С текстом учитываем его размер и отступ
    int availableWidth = contentRect.width() - textSize.width() - m_spacing;
    int availableHeight = contentRect.height() - textSize.height() - m_spacing;

    if (m_textPosition == TextPosition::Left || m_textPosition == TextPosition::Right) {
        return qBound(s_minIconSize, qMin(availableWidth, contentRect.height()),
                      qMax(availableWidth, contentRect.height()));
    } else {
        return qBound(s_minIconSize, qMin(contentRect.width(), availableHeight),
                      qMax(contentRect.width(), availableHeight));
    }
}

void QIndicator::emitStateSignals()
{
    emit stateChanged(static_cast<int>(m_checkState));
    emit toggled(m_checkState == Qt::Checked);
}

void QIndicator::updateLayout()
{
    invalidateCache();
    updateGeometry();
    update();
}