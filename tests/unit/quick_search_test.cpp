#include "QuickSearchDialog.h"

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <iostream>

#define CHECK(c) do { if (!(c)) { std::cerr << "FAILED line " << __LINE__ << ": " #c << std::endl; return 1; } } while (0)

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QWidget parent;
    QuickSearchDialog dlg(&parent, false);
    int ran = -1;
    QString historyText;
    QList<QuickSearchDialog::Item> items;
    items.append({"Posts", QString(), "Page", [&ran](){ ran = 0; }});
    for (int i = 0; i < 500; ++i) // a history of 500 posts, the first one is the oldest
        items.append({QString("Holiday.Video.%1").arg(i), "2026", "History", [&ran, i](){ ran = 1000 + i; }});
    items.append({"Rare.Oldest.Thing", "2020", "History", [&ran](){ ran = 5000; }});
    dlg.setHistorySearch([&historyText](const QString &t){ historyText = t; });
    dlg.setItems(items);

    QLineEdit *edit = dlg.findChild<QLineEdit *>();
    QListWidget *list = dlg.findChild<QListWidget *>();
    CHECK(edit && list);

    edit->setText("holiday");
    CHECK(list->count() == 51);                     // 50 matches and the line "show all in the History"
    QLabel *more = nullptr;
    for (QLabel *l : dlg.findChildren<QLabel *>())
        if (l->text().contains("of 500 shown"))
            more = l;
    CHECK(more && !more->isHidden());
    list->setCurrentRow(50);
    emit list->itemClicked(list->item(50));          // the last line: all the matches in the History
    CHECK(historyText == "holiday");

    // the oldest entry of the history is reachable, and nothing is said about a cut
    edit->setText("rare");
    CHECK(list->count() == 1);
    CHECK(more->isHidden());
    list->setCurrentRow(0);
    emit list->itemClicked(list->item(0));
    CHECK(ran == 5000);

    // without words only the pages and the actions
    edit->setText(QString());
    CHECK(list->count() == 12);
    return 0;
}
