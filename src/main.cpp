#include "database/db.h"
#include "src/MainWindow.h"
#include <QApplication>
#include <QMessageBox>

int
main (int argc, char *argv[])
{
  QApplication app (argc, argv);

  // Шлях до БД: перший аргумент командного рядка, інакше шлях за замовчуванням
  Database db;
  const bool opened = argc > 1 ? db.open (std::string (argv[1])) : db.open ();
  if (!opened)
    {
      QMessageBox::critical (nullptr, "TrailHunt",
                             "Не вдалося відкрити базу даних.\n"
                             "Запуск: APP шлях/до/trailhunt.db");
      return 1;
    }

  MainWindow window (db);
  window.show ();
  window.fitMap ();

  return app.exec ();
}
