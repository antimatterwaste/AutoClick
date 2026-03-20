#ifndef AUTOCLICKWIDGET_H
#define AUTOCLICKWIDGET_H
#include <QLabel>

enum WidgetType {
  WT_DEFAULT = 0,
  WT_FULL_SCEEN_BASE = 1,
};

#include <QWidget>
class BasalWidget : public QWidget {
 public:
  explicit BasalWidget(QWidget *parent = nullptr);

 public:
  void set_bg_color(const QColor &color);
  void set_bg_color_alpha(int alpha);
  void set_movable(bool isDraggable);
  void set_full_screen();

 protected:
  void paintEvent(QPaintEvent *event);
  void mousePressEvent(QMouseEvent *event);
  void mouseReleaseEvent(QMouseEvent *event);
  void mouseMoveEvent(QMouseEvent *event);

 private:
  QColor bg_color_;
  bool is_movable_;
  int mouse_button_type_;
  QPoint mouse_relative_pos_;
};

enum rect_type {
  FULL_RECT = 0,
  LEFT_TOP_RECT = 1,
  RIGHT_TOP_RECT = 2,
  LEFT_BOTTOM_RECT = 3,
  RIGHT_BOTTOM_RECT = 4
};

class QPushButton;
class QTimer;
class QLineEdit;
class QShortcut;
class QWidget;
class QComboBox;
class QHotkey;
class AutoClickWidget : public BasalWidget {
  Q_OBJECT

 public:
  AutoClickWidget(QWidget *parent);
  ~AutoClickWidget();
  void start_select_region();

 protected:
  void mousePressEvent(QMouseEvent *event);
  void mouseReleaseEvent(QMouseEvent *event);
  void mouseMoveEvent(QMouseEvent *event);
  void paintEvent(QPaintEvent *event);

 signals:
  void close_signal();

 private slots:
  void set_selected_region_slot();
  void timer_timeout_auto_click_slot();
  void stop_click_slot();
  void handle_hotkey_activated();

 private:
  void createSystemTray();
  void start_click();
  void init_widget();
  void init_control_widget();
  void stop_select_region();
  void set_option_control_visible(bool bVisble);

 private:
  rect_type rect_type_;
  QPoint begin_select_point_;
  QPoint end_select_point_;
  QPoint current_mouse_pos_;
  QRegion selected_region_;
  QRegion preview_region_;
  QRegion full_region_;

  bool is_mouse_down_;
  bool is_mouse_up_;
  bool is_in_preview_mode_;
  bool is_in_comfirm_mode_;
  bool is_left_button_pressed_;

  int click_count_;
  int click_count_plan_;
  int click_interval_;
  QTimer *click_timer_;
  QWidget *control_widget_;
  QPushButton *button_;
  QLineEdit *repeat_times_edit_;
  QComboBox *interval_edit_;

  QPixmap target_pix;
  QHotkey *hotkey_;
  QHotkey *stop_hotkey_;
  QLabel *tipLabel;
};

#endif  // AUTOCLICKWIDGET_H
