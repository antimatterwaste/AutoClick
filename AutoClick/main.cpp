#include "auto_click.h"

#include <QApplication>

int main(int argc, char *argv[]) {
  QApplication a(argc, argv);
  AutoClickWidget w(nullptr);
  w.hide();
  return a.exec();
}
