#include "theme.h"
#include "hardware.h"
#include <unistd.h>
#include <signal.h>
#include <sys/syscall.h>

struct Process {
    int pid;
    QString name;
    quint64 start,ticks;
    qint64 mib;
};
static Process sample(int pid) {
    auto data=sysvoid::read("/proc/"+QString::number(pid)+"/stat");
    auto end=data.lastIndexOf(')');
    auto fields=data.mid(end+2).split(' ');
    if (end<0 || fields.size()<22) return {};
    return {pid,data.mid(data.indexOf('(')+1,end-data.indexOf('(')-1),fields[19].toULongLong(),
            fields[11].toULongLong()+fields[12].toULongLong(),(fields[21].toLongLong()*sysconf(_SC_PAGESIZE))>>20};
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QWidget w;
    w.setObjectName("base");
    lake::style(w);
    w.setWindowTitle("Task Manager");
    w.setWindowIcon(lake::icon("monitor"));
    w.resize(880,610);
    auto box=new QVBoxLayout(&w);
    box->setContentsMargins(24,18,24,18);
    auto status=new QLabel;
    status->setObjectName("card");
    box->addWidget(status);
    auto filter=new QLineEdit;
    filter->setPlaceholderText("Find an application or process");
    box->addWidget(filter);
    auto table=new QTableWidget(0,4);
    table->setHorizontalHeaderLabels({"Process","PID","CPU %","RAM (MiB)"});
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    table->verticalHeader()->hide();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setShowGrid(false);
    table->setSortingEnabled(true);
    table->sortItems(3,Qt::DescendingOrder);
    box->addWidget(table);
    auto bottom=new QHBoxLayout;
    auto charts=new QPushButton("Performance charts");
    auto stop=new QPushButton("End task");
    auto pause=new QCheckBox("Pause updates");
    bottom->addWidget(pause);
    bottom->addStretch();bottom->addWidget(charts);bottom->addWidget(stop);
    box->addLayout(bottom);
    QHash<int,Process> previous;
    QElapsedTimer clock;clock.start();
    auto refresh=[&] {
        auto selected=table->item(table->currentRow(),1);
        int pid=selected?selected->text().toInt():-1;
        auto scroll=table->verticalScrollBar()->value();
        double dt=qMax<qint64>(1,clock.restart())/1000.0;
        QHash<int,Process> current;
        table->setSortingEnabled(false);table->setRowCount(0);
        auto cpus=qMax(1,QThread::idealThreadCount());
        double total=0;
        for (auto &dir:QDir("/proc").entryList(QDir::Dirs|QDir::NoDotAndDotDot)) {
            if (!dir.toInt()) continue;
            auto p=sample(dir.toInt());if (!p.pid) continue;
            current.insert(p.pid,p);
            auto last=previous.value(p.pid);
            double load=last.start==p.start && p.ticks>=last.ticks ? 100.0*(p.ticks-last.ticks)/sysconf(_SC_CLK_TCK)/dt/cpus:0;
            total+=load;
            if (!p.name.contains(filter->text(),Qt::CaseInsensitive) && !dir.contains(filter->text())) continue;
            int row=table->rowCount();table->insertRow(row);
            int col=0;
            for (auto v:QVariantList{p.name,p.pid,qRound(load*10)/10.0,p.mib}) {
                auto item=new QTableWidgetItem;
                item->setData(Qt::DisplayRole,v);
                table->setItem(row,col++,item);
            }
            if (pid==p.pid && last.start==p.start) table->selectRow(row);
        }
        auto mem=sysvoid::read("/proc/meminfo");
        auto available=mem.section("MemAvailable:",1).simplified().section(' ',0,0).toDouble()/1048576;
        status->setText(QString("Processes   %1         CPU   %2%         Available memory   %3 GiB").arg(current.size()).arg(qMin(total,100.),0,'f',1).arg(available,0,'f',1));
        previous=current;table->setSortingEnabled(true);table->verticalScrollBar()->setValue(scroll);
    };
    QTimer timer;
    QObject::connect(&timer,&QTimer::timeout,&w,[&]{if (!pause->isChecked() && !w.isMinimized()) refresh();});
    QObject::connect(filter,&QLineEdit::textChanged,&w,refresh);
    QObject::connect(charts,&QPushButton::clicked,&w,[]{QProcess::startDetached("plasma-systemmonitor",{});});
    QObject::connect(stop,&QPushButton::clicked,&w,[&]{
        auto item=table->item(table->currentRow(),1);if (!item) return;
        int pid=item->text().toInt();
        auto p=previous.value(pid);
        if (pid<=1 || pid==getpid() || QFileInfo("/proc/"+QString::number(pid)).ownerId()!=getuid()) {
            QMessageBox::information(&w,"End task","Choose another process owned by your account.");return;
        }
        int fd=syscall(SYS_pidfd_open,pid,0);
        if (fd<0) return;
        if (sample(pid).start==p.start && QMessageBox::question(&w,"End task","Ask "+p.name+" to exit? Unsaved work may be lost.",QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes)
            if (syscall(SYS_pidfd_send_signal,fd,SIGTERM,nullptr,0)!=0) QMessageBox::warning(&w,"End task","The process has exited or could not be stopped.");
        close(fd);
    });
    refresh();timer.start(2000);
    w.show();return app.exec();
}
