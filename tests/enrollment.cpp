#include "enrollment.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTimer::singleShot(200,[&]{
        auto dialog=app.activeModalWidget();
        if(!dialog)exit(3);
        auto next=dialog->findChild<QPushButton*>("go");
        if (!next || next->isEnabled())exit(4);
        auto label=dialog->findChild<QFrame*>("enrollment");
        if (!label || label->height()<110) exit(6);
        const auto parts=label->findChildren<QLabel*>();
        if (parts.size()!=2 || parts.last()->text()!="01234567" || !label->rect().contains(parts.last()->geometry())) exit(7);
        dialog->findChild<QCheckBox*>()->click();
        if(!next->isEnabled())exit(5);
        next->click();
    });
    return enrollment::instructions(nullptr,"01234567")?0:1;
}
