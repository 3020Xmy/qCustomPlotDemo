#include "qCustomPlotDemo.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_UseDesktopOpenGL);   // 使用桌面端OpenGL
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);// 共享OpenGL上下文
    // 多重采样提升文本与线条质量
    QSurfaceFormat fmt;
    fmt.setSamples(8);                            
    QSurfaceFormat::setDefaultFormat(fmt);
    QApplication a(argc, argv);
    qCustomPlotDemo w;
    w.show();
    return a.exec();
}
