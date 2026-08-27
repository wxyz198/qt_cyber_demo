#include <QApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QStringList>
#include <QWidget>

namespace
{
constexpr int kMenuWidth = 380;
constexpr int kMenuHeight = 300;
constexpr int kHeaderHeight = 46;
constexpr int kItemHeight = 42;
constexpr int kItemMarginX = 14;
constexpr int kItemSpacing = 6;
constexpr int kChamferSize = 14;
constexpr int kMarginRight = 40;
constexpr int kMarginTop = 80;

struct MenuItem
{
    QString title;
    QString value;
};
}  // namespace

class CyberIndustrialOsdMenu : public QWidget
{
    public:
        explicit CyberIndustrialOsdMenu(QWidget* parent = nullptr) : QWidget(parent)
        {
            setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
            setAttribute(Qt::WA_TranslucentBackground);
            setFocusPolicy(Qt::StrongFocus);
            resize(kMenuWidth, kMenuHeight);

            items_ =
            {
                {"SENSOR PROFILE", "SONY IMX"},
                {"THERMAL AGC", "LINEAR"},
                {"TARGET TRACKING", "AUTO [AI]"},
                {"STREAM BITRATE", "18.5 Mbps"},
                {"HARDWARE SYNC", "LOCKED"}
            };
        }

    protected:
        void keyPressEvent(QKeyEvent* event) override
        {
            if (event->key() == Qt::Key_Up)
            {
                current_index_ = (current_index_ - 1 + items_.size()) % items_.size();
                update();
            }
            else if (event->key() == Qt::Key_Down)
            {
                current_index_ = (current_index_ + 1) % items_.size();
                update();
            }
            else
            {
                QWidget::keyPressEvent(event);
            }
        }

        void paintEvent(QPaintEvent* event) override
        {
            Q_UNUSED(event);
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);

            DrawTechChassis(&painter);
            DrawHeader(&painter);
            DrawItems(&painter);
        }

    private:
        void DrawTechChassis(QPainter* painter)
        {
            painter->save();

            // 建立斜切角八邊形路徑
            QPainterPath path;
            const qreal w = width();
            const qreal h = height();
            const qreal c = kChamferSize;

            path.moveTo(c, 0);
            path.lineTo(w - c, 0);
            path.lineTo(w, c);
            path.lineTo(w, h - c);
            path.lineTo(w - c, h);
            path.lineTo(c, h);
            path.lineTo(0, h - c);
            path.lineTo(0, c);
            path.closeSubpath();

            // 半透明科技深藍底色
            painter->fillPath(path, QColor(8, 14, 22, 230));

            // 外框細發光青線
            QPen border_pen(QColor(0, 230, 255, 140), 1.5);
            painter->setPen(border_pen);
            painter->drawPath(path);

            // 四角裝飾硬體標記線
            QPen accent_pen(QColor(0, 230, 255, 255), 2.5);
            painter->setPen(accent_pen);
            painter->drawLine(c, 0, c + 15, 0);
            painter->drawLine(0, c, 0, c + 15);
            painter->drawLine(w - c - 15, h, w - c, h);
            painter->drawLine(w, h - c - 15, w, h - c);

            painter->restore();
        }

        void DrawHeader(QPainter* painter)
        {
            painter->save();

            QFont header_font = painter->font();
            header_font.setPixelSize(11);
            header_font.setBold(true);
            header_font.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
            painter->setFont(header_font);

            // 標題前置狀態燈
            painter->setBrush(QColor(0, 255, 170, 255));
            painter->setPen(Qt::NoPen);
            painter->drawRect(kItemMarginX + 2, 17, 6, 12);

            painter->setPen(QColor(0, 230, 255, 240));
            painter->drawText(QRect(kItemMarginX + 16, 14, width() - 80, 18),
                              Qt::AlignLeft | Qt::AlignVCenter,
                              "SYSTEM CONTROL UNIT // 01");

            // 分隔導光線
            painter->setPen(QPen(QColor(0, 230, 255, 60), 1.0));
            painter->drawLine(kItemMarginX, kHeaderHeight - 4, width() - kItemMarginX, kHeaderHeight - 4);

            painter->restore();
        }

        void DrawItems(QPainter* painter)
        {
            painter->save();

            QFont item_font = painter->font();
            item_font.setPixelSize(13);
            item_font.setBold(true);
            painter->setFont(item_font);

            for (int i = 0; i < items_.size(); ++i)
            {
                const int item_y = kHeaderHeight + i * (kItemHeight + kItemSpacing);
                const QRect item_rect(kItemMarginX, item_y, width() - 2 * kItemMarginX, kItemHeight);
                const bool is_selected = (i == current_index_);

                DrawSingleItemRow(painter, item_rect, items_[i], is_selected);
            }

            painter->restore();
        }

        void DrawSingleItemRow(QPainter* painter, const QRect& rect,
                               const MenuItem& item, bool is_selected)
        {
            if (is_selected)
            {
                // 漸層高亮光條
                QLinearGradient grad(rect.topLeft(), rect.topRight());
                grad.setColorAt(0.0, QColor(0, 230, 255, 70));
                grad.setColorAt(0.6, QColor(0, 230, 255, 20));
                grad.setColorAt(1.0, QColor(0, 230, 255, 0));

                painter->setBrush(grad);
                painter->setPen(QPen(QColor(0, 230, 255, 200), 1.0));
                painter->drawRect(rect);

                // 左側實心高亮指示色標
                painter->fillRect(QRect(rect.left(), rect.top(), 4, rect.height()),
                                  QColor(0, 255, 220, 255));

                // 項目名稱
                painter->setPen(QColor(255, 255, 255, 255));
                painter->drawText(rect.adjusted(14, 0, -120, 0),
                                  Qt::AlignLeft | Qt::AlignVCenter, item.title);

                // 右側狀態標籤
                DrawValueBadge(painter, rect, item.value, true);
            }
            else
            {
                // 預設未選中底框
                painter->setBrush(QColor(255, 255, 255, 5));
                painter->setPen(QPen(QColor(255, 255, 255, 15), 1.0));
                painter->drawRect(rect);

                painter->setPen(QColor(130, 160, 185, 200));
                painter->drawText(rect.adjusted(14, 0, -120, 0),
                                  Qt::AlignLeft | Qt::AlignVCenter, item.title);

                DrawValueBadge(painter, rect, item.value, false);
            }
        }

        void DrawValueBadge(QPainter* painter, const QRect& row_rect,
                            const QString& value, bool is_selected)
        {
            constexpr int badge_w = 110;
            constexpr int badge_h = 24;
            const int badge_x = row_rect.right() - badge_w - 8;
            const int badge_y = row_rect.top() + (row_rect.height() - badge_h) / 2;
            const QRect badge_rect(badge_x, badge_y, badge_w, badge_h);

            if (is_selected)
            {
                painter->setBrush(QColor(0, 40, 50, 220));
                painter->setPen(QPen(QColor(0, 255, 200, 200), 1.0));
                painter->drawRect(badge_rect);

                painter->setPen(QColor(0, 255, 200, 255));
            }
            else
            {
                painter->setBrush(QColor(15, 20, 26, 180));
                painter->setPen(QPen(QColor(255, 255, 255, 25), 1.0));
                painter->drawRect(badge_rect);

                painter->setPen(QColor(100, 130, 150, 180));
            }

            QFont badge_font = painter->font();
            badge_font.setPixelSize(11);
            painter->setFont(badge_font);
            painter->drawText(badge_rect, Qt::AlignCenter, value);
        }

        QList<MenuItem> items_;
        int current_index_ = 0;
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    CyberIndustrialOsdMenu menu;
    menu.show();

    const QRect screen_geo = QGuiApplication::primaryScreen()->geometry();
    const int pos_x = screen_geo.width() - kMenuWidth - kMarginRight;
    const int pos_y = kMarginTop;
    menu.move(pos_x, pos_y);

    return app.exec();
}