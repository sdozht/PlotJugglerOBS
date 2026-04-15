#ifndef UI_LANGUAGE_MANAGER_H
#define UI_LANGUAGE_MANAGER_H

#include <QString>

class QApplication;

namespace PJ
{
namespace UiLanguageManager
{

QString currentLanguage();
bool setLanguage(QApplication& app, const QString& language);
void initialize(QApplication& app);

}  // namespace UiLanguageManager
}  // namespace PJ

#endif  // UI_LANGUAGE_MANAGER_H
