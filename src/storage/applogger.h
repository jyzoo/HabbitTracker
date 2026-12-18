#ifndef APPLOGGER_H
#define APPLOGGER_H

// Централизованно подключает файловый журнал сообщений Qt.
namespace AppLogger {
// Устанавливает обработчик Qt, который пишет сообщения в ротируемый файл.
void install();
}

#endif
