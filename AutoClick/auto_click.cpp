#include "auto_click.h"
#include <QApplication>
#include <QBitmap>
#include <QComboBox>
#include <QDebug>
#include <QDesktopWidget>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QHotkey>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QShortcut>
#include <QSystemTrayIcon>
#include <QTime>
#include <QTimer>
#include <QWidget>
#include "windows.h"

const QSize kButtonDefaultSize(100, 30);
const QColor kMaskColor(0, 0, 0, 150);
const QRegion kNullPaintRegin(QRect(0, 0, 0, 0), QRegion::Rectangle);
const QFont kFont("Lucida Console");

BasalWidget::BasalWidget(QWidget *parent)
    : QWidget(parent),
      bg_color_("#000000"),
      is_movable_(false),
      mouse_button_type_(Qt::NoButton),
      mouse_relative_pos_(QPoint(0, 0)) {
  setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
  setAttribute(Qt::WA_TranslucentBackground);
}

void BasalWidget::set_bg_color(const QColor &color) {
  bg_color_ = color;
  update();
}

void BasalWidget::set_bg_color_alpha(int alpha) {
  bg_color_.setAlpha(alpha);
  update();
}

void BasalWidget::set_movable(bool is_movable) { is_movable_ = is_movable; }

void BasalWidget::set_full_screen() {
  if (!qApp->desktop()) {
    return;
  }
  setFixedSize(qApp->desktop()->size());
  if (parentWidget() == nullptr) {
    move(0, 0);
  } else {
    setParent(nullptr);
    move(0, 0);
  }
}

void BasalWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(bg_color_);
  painter.drawRect(rect());
}

void BasalWidget::mousePressEvent(QMouseEvent *event) {
  mouse_button_type_ = static_cast<int>(event->button());
  if (!is_movable_) {
    return;
  }
  mouse_relative_pos_ = event->pos();
}

void BasalWidget::mouseReleaseEvent(QMouseEvent *event) {
  mouse_button_type_ = static_cast<int>(event->button());
  if (!is_movable_) {
    return;
  }
}

void BasalWidget::mouseMoveEvent(QMouseEvent *event) {
  if (!is_movable_ || mouse_button_type_ == Qt::RightButton) {
    return;
  }
  move(event->globalPos() - mouse_relative_pos_);
}

AutoClickWidget::AutoClickWidget(QWidget *parent)
    : BasalWidget(parent),
      rect_type_(FULL_RECT),
      begin_select_point_(QPoint(0, 0)),
      end_select_point_(QPoint(0, 0)),
      current_mouse_pos_(QPoint(0, 0)),
      is_mouse_down_(false),
      is_mouse_up_(true),
      is_in_preview_mode_(false),
      is_in_comfirm_mode_(false),
      is_left_button_pressed_(false),
      click_count_(0),
      click_count_plan_(-1),
      click_interval_(0),
      click_timer_(nullptr),
      control_widget_(nullptr),
      button_(nullptr),
      repeat_times_edit_(nullptr),
      interval_edit_(nullptr),
      target_pix(QPixmap(":/Resources/target.png")),
      hotkey_(nullptr),
      stop_hotkey_(nullptr) {
  init_widget();
}

AutoClickWidget::~AutoClickWidget() {}

void AutoClickWidget::init_widget() {
  createSystemTray();
  setWindowFlag(Qt::Tool);
  setAttribute(Qt::WA_MouseTracking, true);
  setAttribute(Qt::WA_TranslucentBackground, true);
  setFixedSize(qApp->desktop()->size());
  move(0, 0);

  init_control_widget();

  full_region_ = QRegion(qApp->desktop()->rect(), QRegion::Rectangle);
  preview_region_ = kNullPaintRegin;
  selected_region_ = kNullPaintRegin;

  if (!hotkey_) {
    hotkey_ = new QHotkey(QKeySequence("shift+alt+f1"), true, this);
    connect(hotkey_, &QHotkey::activated, this,
            &AutoClickWidget::handle_hotkey_activated);
  }
  if (!stop_hotkey_) {
    hotkey_ = new QHotkey(QKeySequence("shift+alt+f2"), true, this);
    connect(hotkey_, &QHotkey::activated, this,
            &AutoClickWidget::stop_click_slot);
  }
}

void AutoClickWidget::init_control_widget() {
  if (!button_) {
    button_ = new QPushButton(this);
    connect(button_, &QPushButton::clicked, this,
            &AutoClickWidget::set_selected_region_slot);
    button_->setText("Start Click");
    button_->setStyleSheet(
        "QPushButton{background-color:black;opacity:70%;border-style:outset;"
        "border-radius:0px;"
        "font-style:Courier;color:rgb(60, 224, "
        "194)}QPushButton:hover{background-color:rgb(34, 40, 42);border-"
        "style:outset;border-radius:0px;font-style:MingLiU-ExtB;}QPushButton:"
        "pressed{background-color:#5a191b;border-style:inset;font-style:"
        "MingLiU-ExtB;}");
    button_->setFont(kFont);
    button_->setFixedSize(kButtonDefaultSize);
  }
  if (!repeat_times_edit_) {
    repeat_times_edit_ = new QLineEdit(this);
    connect(repeat_times_edit_, &QLineEdit::returnPressed, this,
            &AutoClickWidget::set_selected_region_slot);
    repeat_times_edit_->setStyleSheet(
        "QLineEdit{background-color:rgba(46, 139, "
        "87, 100);border-style:outset;border-radius:0px;"
        "color:rgb(50, 255, 14)}");
    repeat_times_edit_->setPlaceholderText("Times");
    repeat_times_edit_->setValidator(new QIntValidator(-1, INT_MAX));
    repeat_times_edit_->setFixedSize(kButtonDefaultSize);
    repeat_times_edit_->setFont(kFont);
  }
  if (!interval_edit_) {
    interval_edit_ = new QComboBox(this);
    int downArrowWidth = kButtonDefaultSize.height() / 3;
    int downArrowHeight = kButtonDefaultSize.height() / 3;
    interval_edit_->setStyleSheet(
        QString(
            "QComboBox{background-color:rgba(46, 139, "
            "87, 100);border-style:outset;border-radius:0px;"
            "color:rgb(50, 255, "
            "14)}"
            "QComboBox::down-arrow{border-image:url(:/Resources/"
            "down-arrow.png);background-image-width:%1px;background-image-"
            "height:"
            "%2px;}"
            "QComboBox::drop-down{border:none;}"
            "QComboBox "
            "QAbstractItemView{border:none;outline:0px;background:transparent;"
            "background-color:rgba(16, 109, 57, 100);color:rgb(50, 255, 14);}"
            "QComboBox "
            "QAbstractItemView::item:selected{background-color:rgb(128, 128, "
            "128);}"

            "QComboBox QScrollBar:vertical{"
            "    background-color: transparent;"
            "    width: 8px;"
            "    margin: 0px;"
            "}"
            "QComboBox QScrollBar::handle:vertical{"
            "    background-color: rgba(255, 255, 255, 100);"
            "    border-radius: 4px;"
            "    min-height: 20px;"
            "}"
            "QComboBox QScrollBar::add-line:vertical, "
            "QScrollBar::sub-line:vertical{"
            "    height: 0px;"
            "}"
            "QComboBox QScrollBar::add-page:vertical, "
            "QScrollBar::sub-page:vertical{"
            "    background: transparent;"
            "}")
            .arg(downArrowWidth)
            .arg(downArrowHeight));
    interval_edit_->setValidator(new QRegularExpressionValidator(
        QRegularExpression("[1-9]?[0-9]?$|100$|0$"), nullptr));
    interval_edit_->setFixedSize(kButtonDefaultSize);
    interval_edit_->setFont(kFont);
    interval_edit_->setView(new QListView(this));
    interval_edit_->view()->parentWidget()->setAttribute(
        Qt::WA_TranslucentBackground);
    interval_edit_->view()->parentWidget()->setWindowFlag(
        Qt::FramelessWindowHint);
    interval_edit_->addItem("0.1s", 100);
    interval_edit_->addItem("0.3s", 300);
    interval_edit_->addItem("0.5s", 500);
    interval_edit_->addItem("1s", 1000);
    interval_edit_->addItem("2s", 2000);
    interval_edit_->addItem("3s", 3000);
    interval_edit_->addItem("4s", 4000);
    interval_edit_->addItem("5s", 5000);
    interval_edit_->addItem("10s", 10000);
    interval_edit_->addItem("20s", 20000);
    interval_edit_->addItem("30s", 30000);
    interval_edit_->addItem("1min", 60000);
    interval_edit_->addItem("2min", 120000);
    interval_edit_->addItem("5min", 300000);
  }
  if (!control_widget_) {
    control_widget_ = new QWidget(this);
    int width = button_->width() + repeat_times_edit_->width() +
                interval_edit_->width();
    int height = kButtonDefaultSize.height();
    control_widget_->setFixedSize(width, height);
    QHBoxLayout *layout = new QHBoxLayout(control_widget_);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(interval_edit_);
    layout->addWidget(repeat_times_edit_);
    layout->addWidget(button_);
    layout->setSpacing(0);
    control_widget_->setLayout(layout);
    control_widget_->hide();
  }
}

void AutoClickWidget::start_select_region() {
  show();
  raise();
}

void AutoClickWidget::set_selected_region_slot() {
  selected_region_ = preview_region_;
  if (repeat_times_edit_) {
    click_count_plan_ = repeat_times_edit_->text().toInt();
  }
  hide();
  start_click();
}

void AutoClickWidget::stop_select_region() {}

void AutoClickWidget::mousePressEvent(QMouseEvent *event) {
  current_mouse_pos_ = event->pos();
  if (Qt::RightButton == event->button()) {
    if (kNullPaintRegin == preview_region_) {
      hide();
    } else {
      is_in_preview_mode_ = false;
      preview_region_ = kNullPaintRegin;
      set_option_control_visible(false);
      update();
    }
  } else {
    is_left_button_pressed_ = true;
    set_option_control_visible(false);
    is_in_preview_mode_ = true;
    begin_select_point_ = event->pos();
    update();
  }
}

void AutoClickWidget::mouseReleaseEvent(QMouseEvent *event) {
  current_mouse_pos_ = event->pos();
  if (Qt::LeftButton == event->button()) {
    is_left_button_pressed_ = false;
    end_select_point_ = event->pos();
    control_widget_->move(preview_region_.boundingRect().x() +
                              preview_region_.boundingRect().width() -
                              control_widget_->width(),
                          preview_region_.boundingRect().y() +
                              preview_region_.boundingRect().height() + 1);
    control_widget_->show();
    repeat_times_edit_->setFocus();
    update();
  } else {
    event->ignore();
    return;
  }
}

void AutoClickWidget::mouseMoveEvent(QMouseEvent *event) {
  current_mouse_pos_ = event->pos();
  int bx = begin_select_point_.x();
  int by = begin_select_point_.y();
  int ex = event->pos().x();
  int ey = event->pos().y();
  int width = qAbs(bx - ex);
  int height = qAbs(by - ey);
  QPoint topLeft, bottomRight;
  if (bx > ex && by > ey) {
    rect_type_ = LEFT_TOP_RECT;
    topLeft = event->pos();
    bottomRight = begin_select_point_;
  }
  if (bx > ex && by < ey) {
    rect_type_ = LEFT_BOTTOM_RECT;
    topLeft = QPoint(begin_select_point_.x() - width, begin_select_point_.y());
    bottomRight =
        QPoint(begin_select_point_.x(), begin_select_point_.y() + height);
  }
  if (bx < ex && by > ey) {
    rect_type_ = RIGHT_TOP_RECT;
    topLeft = QPoint(begin_select_point_.x(), begin_select_point_.y() - height);
    bottomRight =
        QPoint(begin_select_point_.x() + width, begin_select_point_.y());
  }
  if (bx < ex && by < ey) {
    rect_type_ = RIGHT_BOTTOM_RECT;
    topLeft = begin_select_point_;
    bottomRight = event->pos();
  }
  if (is_left_button_pressed_) {
    QRect previewRect(topLeft, bottomRight);
    preview_region_ = QRegion(previewRect, QRegion::Rectangle);
  }
  update();
}

void AutoClickWidget::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event)
  QColor previewBorderColor(255, 255, 255, 100);
  QRegion paintRegion = full_region_ - preview_region_;
  QPainter painter(this);
  painter.setPen(Qt::NoPen);
  painter.setBrush(kMaskColor);
  painter.setClipRegion(paintRegion);
  painter.drawRect(rect());
  painter.setClipRegion(rect());

  if (!is_left_button_pressed_ && kNullPaintRegin == preview_region_) {
    painter.setPen(Qt::gray);
    painter.drawLine(0, QCursor::pos().y(), width(), QCursor::pos().y());
    painter.drawLine(QCursor::pos().x(), 0, QCursor::pos().x(), height());
  }
  if (is_left_button_pressed_ && kNullPaintRegin != preview_region_) {
    int dx{0}, dy{0};
    switch (rect_type_) {
      case FULL_RECT:
        // NOTHING;
        break;
      case LEFT_TOP_RECT:
        dx = -1;
        dy = -1;
        break;
      case RIGHT_TOP_RECT:
        dx = 1;
        dy = -1;
        break;
      case LEFT_BOTTOM_RECT:
        dx = -1;
        dy = 1;
        break;
      case RIGHT_BOTTOM_RECT:
        dx = 1;
        dy = 1;
        break;
      default:
        break;
    }
    painter.setPen(previewBorderColor);
    int x = QCursor::pos().x();
    int y = QCursor::pos().y();
    painter.drawLine(0, y + dy, width(), y + dy);
    painter.drawLine(x + dx, 0, x + dx, height());
    painter.setBrush(/*Qt::NoBrush*/ QColor(0, 0, 0, 50));
    painter.drawRect(preview_region_.boundingRect().x() - 1,
                     preview_region_.boundingRect().y() - 1,
                     preview_region_.boundingRect().width() + 1,
                     preview_region_.boundingRect().height() + 1);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 1));
    painter.drawRect(preview_region_.boundingRect());
    target_pix.scaled(30, 30);
    QPoint centerOfPreview = preview_region_.boundingRect().center();
    painter.drawPixmap(centerOfPreview.x() - 15, centerOfPreview.y() - 15, 30,
                       30, target_pix);
  }
  if (!is_left_button_pressed_ && kNullPaintRegin != preview_region_) {
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 1));
    painter.drawRect(preview_region_.boundingRect());
    target_pix.scaled(30, 30);
    QPoint centerOfPreview = preview_region_.boundingRect().center();
    painter.drawPixmap(centerOfPreview.x() - 15, centerOfPreview.y() - 15, 30,
                       30, target_pix);
    painter.setPen(previewBorderColor);
    painter.drawRect(preview_region_.boundingRect().x() - 1,
                     preview_region_.boundingRect().y() - 1,
                     preview_region_.boundingRect().width() + 1,
                     preview_region_.boundingRect().height() + 1);
  }
}

void AutoClickWidget::start_click() {
  if (!click_timer_) {
    click_timer_ = new QTimer(this);
    connect(click_timer_, &QTimer::timeout, this,
            &AutoClickWidget::timer_timeout_auto_click_slot);
  }
  if (interval_edit_) {
    click_timer_->start(interval_edit_->currentData().toInt());
  }
  ++click_count_;
}

void AutoClickWidget::timer_timeout_auto_click_slot() {
  if (click_count_plan_ >= 0 && click_count_plan_ >= 0 &&
      click_count_ > click_count_plan_) {
    stop_click_slot();
  }
  QPoint base = selected_region_.boundingRect().topLeft();
  DWORD x = static_cast<DWORD>(base.x() +
                               selected_region_.boundingRect().width() / 2);
  DWORD y = static_cast<DWORD>(base.y() +
                               selected_region_.boundingRect().height() / 2);
  SetCursorPos(static_cast<int>(x), static_cast<int>(y));
  mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTDOWN, x, y, 0, 0);
  mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTUP, x, y, 0, 0);
  if (click_count_plan_ >= 0) {
    ++click_count_;
  }
}

void AutoClickWidget::stop_click_slot() {
  if (click_timer_) {
    click_timer_->stop();
  }
  click_count_ = 0;
}

void AutoClickWidget::handle_hotkey_activated() { start_select_region(); }

void AutoClickWidget::createSystemTray() {
  QSystemTrayIcon *tray = new QSystemTrayIcon;

  QString text = "AC";
  QFont font;
  font.setFamily("microsoft yahei");
  font.setPixelSize(50);
  QFontMetrics metrics(font);
  double ratio = static_cast<double>(metrics.width(text)) / metrics.height();
  double pixel_size = 50. / ratio;
  font.setPixelSize(pixel_size);
  QPixmap pix(60, 60);
  pix.fill(Qt::transparent);
  QPainter painter(&pix);
  painter.setPen(Qt::white);
  painter.setFont(font);
  painter.drawText(pix.rect(), Qt::AlignCenter, text);

  tray->setIcon(pix);
  tray->setToolTip("[start] shift+alt+f1  [stop] shift+alt+f2");
  tray->show();

  QMenu *menu = new QMenu;
  QAction *exitAct = new QAction("quit");
  QObject::connect(exitAct, &QAction::triggered, qApp, &QApplication::quit);

  menu->addAction(exitAct);
  tray->setContextMenu(menu);

  QPixmap null_pix(1, 1);
  null_pix.fill(Qt::transparent);
  tray->showMessage("", "[start] shift + alt + F1\n\n[stop] shift + alt + F2",
                    null_pix, 3000);
}

void AutoClickWidget::set_option_control_visible(bool bVisible) {
  if (control_widget_) {
    control_widget_->setVisible(bVisible);
  }
}
