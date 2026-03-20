#include "auto_click.h"

#include <QApplication>
#include <QMessageBox>
#include <QSharedMemory>

int main(int argc, char *argv[]) {
  QApplication a(argc, argv);
  static QSharedMemory *shared_memory = new QSharedMemory("AutoClick_2022");
  if (!shared_memory->create(1)) {
    QMessageBox::warning(nullptr, "Warning", "The program is already running.");
    shared_memory->deleteLater();
    shared_memory = nullptr;
    qApp->quit();
    return -1;
  }
  AutoClickWidget w(nullptr);
  w.hide();
  return a.exec();
}
