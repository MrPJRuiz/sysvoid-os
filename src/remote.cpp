#include "theme.h"
void remotePanel(QWidget &window);
int main(int argc,char **argv){
    QApplication app(argc,argv);
    app.setApplicationDisplayName("SSH and SFTP");
    QWidget window;
    window.setObjectName("base");
    window.setWindowTitle("SSH and SFTP");
    window.setWindowIcon(lake::icon("terminal"));
    lake::style(window);
    remotePanel(window);
    window.resize(640,380);
    window.show();
    return app.exec();
}
