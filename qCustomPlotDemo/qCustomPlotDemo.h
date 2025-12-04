// 本项目主窗口头文件：定义界面与数据刷新逻辑
#pragma once

// Qt 基础组件
#include <QtWidgets/QWidget>
#include <QtCore/QTimer>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtGui/QResizeEvent>
#include <QtCore/QThread>
#include <cmath>
#include <QtCore/QRandomGenerator>

#include "ui_qCustomPlotDemo.h"
#include "qcustomplot.h"


QT_BEGIN_NAMESPACE
namespace Ui { class qCustomPlotDemoClass; };
QT_END_NAMESPACE

/*------------
    数据生成类
---------------*/
class DataWorker : public QObject
{
    Q_OBJECT
public:
    explicit DataWorker(int graphCount, QObject* parent = nullptr);
    ~DataWorker();
private:
    int m_lastKey = 0;      // 样本索引
    int m_graphCount = 0;   // 视图数量
    QTimer* m_timer = nullptr;  // 数据生成定时器
////---------------------------------------------------------------------------------------------------------------------------------------
////-----------------------------------------------------------------处理(handle)模块------------------------------------------------------
////---------------------------------------------------------------------------------------------------------------------------------------
public slots:
    // 暂停生成
    void handle_Stop();
    // 开始生成
    void handle_Start();
private slots:
    // 生成数据
    void handle_doGenerate();
signals:
    // 数据就绪
    void handle_sendDataReady(int idx, const QVector<double>& keys, const QVector<double>& values, int lastKey);
};

/*----------
    主窗口类
-------------*/
class qCustomPlotDemo : public QWidget
{
    Q_OBJECT

public:
    ~qCustomPlotDemo();
    qCustomPlotDemo(QWidget *parent = nullptr);
private:
    int m_key = 0;  // 样本索引
    bool m_running = false;     // 运行状态
    int m_capPoints = 500000;   // 数据上限（超过后替换最旧数据）
    QThread* m_workerThread = nullptr; // 子线程
    Ui::qCustomPlotDemoClass* ui;
    QVector<QCPGraph*> m_graphs;    // 折线图数组
    QVector<QCustomPlot*> m_plots;  // 绘图控件数组
    DataWorker* m_worker = nullptr; // 数据生成器
    QPushButton* m_startBtn = nullptr;  // 开始按钮
    QPushButton* m_pauseBtn = nullptr;  // 暂停按钮
////---------------------------------------------------------------------------------------------------------------------------------------
////-----------------------------------------------------------------初始化(init)模块------------------------------------------------------
////---------------------------------------------------------------------------------------------------------------------------------------
private:
    // 初始化信号槽
    void init_Connect();
    // 初始化主界面
    void init_mainWidget();
    // 初始化数据生成模块
    void init_workerModule();
////---------------------------------------------------------------------------------------------------------------------------------------
////-----------------------------------------------------------------处理(handle)模块------------------------------------------------------
////---------------------------------------------------------------------------------------------------------------------------------------
private slots:
    // 开始生成数据
    void handle_startGeneration();
    // 暂停生成数据
    void handle_pauseGeneration();
    // 显示数据
    void handle_showData(int idx, const QVector<double>& keys, const QVector<double>& values, int lastKey);
};
