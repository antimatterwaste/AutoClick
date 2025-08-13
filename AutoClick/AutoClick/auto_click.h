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
  // 背景颜色;
  void set_bg_color(const QColor &color);
  // 背景颜色透明度;
  void set_bg_color_alpha(int alpha);
  // 是否鼠标拖动;
  void set_movable(bool isDraggable);
  // 设置为全屏大小;
  void set_full_screen();

 protected:
  virtual void paintEvent(QPaintEvent *event);
  virtual void mousePressEvent(QMouseEvent *event);
  virtual void mouseReleaseEvent(QMouseEvent *event);
  virtual void mouseMoveEvent(QMouseEvent *event);

 private:
  //// 属性;
  QColor bg_color_;  // 填充颜色;
  bool is_movable_;  // 是否可鼠标拖动;
  //// 标记;
  int mouse_button_type_;      // 鼠标按钮类型;
  QPoint mouse_relative_pos_;  // 鼠标相对控件的位置;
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
  // 开始选择区域;
  void start_select_region();

 protected:
  void mousePressEvent(QMouseEvent *event);
  void mouseReleaseEvent(QMouseEvent *event);
  void mouseMoveEvent(QMouseEvent *event);
  void paintEvent(QPaintEvent *event);
  // bool eventFilter(QObject* obj, QEvent* event);
 signals:
  void close_signal();
 private slots:
  // 确认设置区域;
  void set_selected_region_slot();
  // 超时自动点击;
  void timer_timeout_auto_click_slot();
  // 停止自动点击;
  void stop_click_slot();

  void handle_hotkey_activated();

 private:
  // 开始点击;
  void start_click();
  // 初始化控件;
  void init_widget();
  // 初始化控制模组;
  void init_control_widget();
  // 取消选择区域;
  void stop_select_region();
  // 控制选项控件显隐;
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
};

#endif  // AUTOCLICKWIDGET_H
