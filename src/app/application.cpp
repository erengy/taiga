/**
 * Taiga
 * Copyright (C) 2010-2026, Eren Okka
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "application.hpp"

#include <QDir>
#include <QFileInfo>
#include <QLocalSocket>
#include <QMouseEvent>
#include <QTimer>
#include <QTranslator>
#include <chrono>
#include <format>

#include "app/migration.hpp"
#include "base/log.hpp"
#include "base/string.hpp"
#include "gui/main/main_window.hpp"
#include "gui/settings/settings.hpp"
#include "gui/utils/image_provider.hpp"
#include "gui/utils/theme.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "share/discord.hpp"
#include "share/http.hpp"
#include "sync/queue.hpp"
#include "taiga/config.h"
#include "taiga/path.hpp"
#include "taiga/settings_store.hpp"
#include "taiga/version.hpp"
#include "track/media.hpp"
#include "track/update_session.hpp"

namespace app {

Application::Application(int& argc, char* argv[])
    : QApplication(argc, argv), sharedMemory_(TAIGA_APP_NAME) {
  setApplicationName("taiga");
  setApplicationDisplayName("Taiga");
  setApplicationVersion(QString::fromStdString(taiga::version().to_string()));
  setOrganizationDomain("taiga.moe");
  setOrganizationName("erengy");
}

Application::~Application() {
  if (window_) {
    window_->hide();
  }
}

int Application::run() {
  parseCommandLine();

  initLogger();

  const auto version = taiga::version().to_string();
  const auto fileInfo = QFileInfo{QCoreApplication::applicationFilePath()};
  const auto lastModified = fileInfo.lastModified().toString(Qt::DateFormat::ISODate);
  qDebug() << u"Version %1 (%2)"_s.arg(version).arg(lastModified);
  if (!parser_.optionNames().isEmpty()) {
    qDebug() << "Options:" << parser_.optionNames().join(", ");
  }

  if (options_.quit) {
    quitPreviousInstance();
    return 0;
  }

  if (hasPreviousInstance()) {
    activatePreviousInstance();
    qDebug() << "Another instance of Taiga is running.";
    return 0;
  }

  connect(&localServer_, &QLocalServer::newConnection, this, &Application::onNewConnection);
  localServer_.listen(TAIGA_APP_NAME);

  if (!taiga::settingsStore()->exists()) {
    app::migrateSettingsFromV1();
  }
  taiga::settingsStore()->setValue("meta.version", version);

  // History and queue use the database's connection, so init it first.
  const bool databaseExists = anime::db()->exists();
  anime::db()->init();
  if (!databaseExists) app::migrateDatabaseFromV1();

  const bool historyExists = anime::history()->exists();
  anime::history()->init();
  if (!historyExists) app::migrateHistoryFromV1();

  const bool queueExists = sync::queue()->exists();
  sync::queue()->init();
  if (!queueExists) app::migrateQueueFromV1();

  track::media::detection()->init();
  track::updateSession()->init();
  share::discord::presence()->init();
  share::http::webhook()->init();
  gui::imageProvider()->init();

  gui::theme()->initStyle();
  setWindowIcon(gui::theme()->getIcon("taiga", "png"));

  QTranslator translator;
  if (translator.load(QLocale::system(), "taiga", "_", ":/i18n") ||
      translator.load("taiga_en", ":/i18n")) {
    installTranslator(&translator);
  }

  // The window may be hidden in the tray, so we quit explicitly instead.
  setQuitOnLastWindowClosed(false);

  window_ = new gui::MainWindow();
  window_->init();

  if (!(gui::settings::startInTray() && window_->canHideToTray())) {
    showMainWindow();
  }

  return QApplication::exec();
}

void Application::showMainWindow() {
#ifdef Q_OS_WINDOWS
  // Delay showing the window to avoid a white flash.
  window_->setWindowOpacity(0.0);
  window_->show();
  QTimer::singleShot(std::chrono::milliseconds(50), window_, [this]() {
    if (window_) {
      window_->setWindowOpacity(1.0);
    }
  });
#else
  window_->show();
#endif
}

bool Application::isDebug() const {
  return options_.debug;
}

bool Application::isVerbose() const {
  return options_.verbose;
}

gui::MainWindow* Application::mainWindow() const {
  return window_.get();
}

bool Application::notify(QObject* receiver, QEvent* event) {
  // Restrict double-click events to left mouse button.
  if (event->type() == QEvent::MouseButtonDblClick &&
      static_cast<QMouseEvent*>(event)->button() != Qt::LeftButton) {
    return true;
  }

  return QApplication::notify(receiver, event);
}

bool Application::hasPreviousInstance() {
  return !sharedMemory_.create(1);
}

void Application::activatePreviousInstance() {
  QLocalSocket socket;
  socket.connectToServer(TAIGA_APP_NAME);
  socket.waitForConnected(std::chrono::milliseconds(1000).count());
}

void Application::quitPreviousInstance() {
  QLocalSocket socket;
  socket.connectToServer(TAIGA_APP_NAME);

  if (!socket.waitForConnected(std::chrono::milliseconds(1000).count())) return;

  socket.write("quit");
  socket.flush();

  // The instance exits after receiving the command. Waiting for it to close the
  // connection lets callers (such as the installer) know that it is gone.
  socket.waitForDisconnected(std::chrono::milliseconds(5000).count());
}

void Application::initLogger() const {
  const auto directory = u"%1/logs"_s.arg(taiga::getDataPath());
  QDir().mkpath(directory);

  const auto date = QDate::currentDate().toString(Qt::DateFormat::ISODate);
  const auto path = u"%1/%2_%3.log"_s.arg(directory, TAIGA_APP_NAME, date);

  base::initLogging(path, options_.debug ? QtDebugMsg : QtWarningMsg);
}

void Application::onNewConnection() {
  while (auto socket = localServer_.nextPendingConnection()) {
    socket->waitForReadyRead(std::chrono::milliseconds(1000).count());
    const auto command = QString::fromUtf8(socket->readAll()).trimmed();
    socket->deleteLater();

    if (command == u"quit"_s) {
      QMetaObject::invokeMethod(this, &QApplication::quit, Qt::QueuedConnection);
      return;
    }
  }
  if (window_) {
    window_->displayWindow();
  }
}

void Application::parseCommandLine() {
  parser_.addOptions({
      {"debug", QCoreApplication::translate("main", "Enable debug mode")},
      {"quit", QCoreApplication::translate("main", "Quit the running instance")},
      {"verbose", QCoreApplication::translate("main", "Enable verbose output")},
  });

  // This stops the current process in case of an error (e.g. an unknown option was passed).
  parser_.process(QCoreApplication::arguments());

#ifdef _DEBUG
  options_.debug = true;
#else
  options_.debug = parser_.isSet("debug");
#endif
  options_.verbose = parser_.isSet("verbose");
  options_.quit = parser_.isSet("quit");
}

}  // namespace app
