// the wheel over a number box or a list that is not selected scrolls the page; once selected, it changes the value
#include "WheelGuard.h"
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QComboBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <cstdio>

static int failures = 0;
static void check(bool cond, const char *what)
{
    if (!cond) { std::printf("FAIL %s\n", what); ++failures; }
}

static void wheel(QWidget *w, int delta)
{
    const QPoint pos = w->rect().center();
    QWheelEvent e(QPointF(pos), QPointF(w->mapToGlobal(pos)), QPoint(), QPoint(0, delta), Qt::NoButton, Qt::NoModifier,
                  Qt::NoScrollPhase, false);
    QApplication::sendEvent(w, &e);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.installEventFilter(new WheelGuard(&app));

    QScrollArea area;
    QWidget *page = new QWidget;
    QVBoxLayout *lay = new QVBoxLayout(page);
    QLineEdit *other = new QLineEdit; // has the focus when the window opens
    lay->addWidget(other);
    QSpinBox *spin = new QSpinBox;
    spin->setRange(0, 100);
    spin->setValue(50);
    QComboBox *combo = new QComboBox;
    combo->addItems(QStringList() << "a" << "b" << "c");
    lay->addWidget(spin);
    lay->addWidget(combo);
    QLabel *tall = new QLabel("x");
    tall->setMinimumHeight(2000); // the page scrolls
    lay->addWidget(tall);
    area.setWidgetResizable(true);
    area.setWidget(page);
    area.resize(300, 300);
    area.show();
    other->setFocus();
    QApplication::processEvents();
    check(area.verticalScrollBar()->maximum() > 0, "the page should scroll");

    // not selected: the value does not change, the page scrolls
    area.verticalScrollBar()->setValue(0);
    wheel(spin, -120);
    QApplication::processEvents();
    check(spin->value() == 50, "the number box changed without being selected");
    check(area.verticalScrollBar()->value() > 0, "the page did not scroll");
    wheel(spin->findChild<QLineEdit *>(), -120); // over the text of the number box
    check(spin->value() == 50, "the text field of the number box changed the value");
    wheel(combo, -120);
    check(combo->currentIndex() == 0, "the list changed without being selected");

    // selected: the value changes
    spin->setFocus();
    QApplication::processEvents();
    if (spin->hasFocus())
    {
        wheel(spin, 120);
        check(spin->value() == 51, "the selected number box should change");
    }
    else
        std::printf("      (no focus with this platform: this part is skipped)\n");

    if (failures == 0)
        std::printf("wheel_guard_test: OK\n");
    return failures ? 1 : 0;
}
