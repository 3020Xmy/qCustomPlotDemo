#include "qCustomPlotDemo.h"

/*------------
    数据生成类
---------------*/
DataWorker::DataWorker(int graphCount, QObject* parent)
    : QObject(parent)
    , m_graphCount(graphCount)
{

}

DataWorker::~DataWorker() {

}

/*  暂停生成
*/
void DataWorker::handle_Stop()
{
    if (m_timer && m_timer->isActive()) {
        m_timer->stop();
    }
}

/*  开始生成
*/
void DataWorker::handle_Start()
{
    if (!m_timer) {
        m_timer = new QTimer(this);
        m_timer->setInterval(1000);
        //信号：数据生成定时器触发    槽：生成数据
        connect(m_timer, &QTimer::timeout, this, &DataWorker::handle_doGenerate);
    }
    if (!m_timer->isActive()) {
        m_timer->start();
    }
}

/*  生成数据
*/
void DataWorker::handle_doGenerate()
{
    const int count = 10000;
    QVector<double> keys;
    keys.reserve(count);
    for (int i = 0; i < count; ++i) {
        keys.push_back(++m_lastKey);
    }

    const double pi = 3.14159265358979323846;
    for (int idx = 0; idx < m_graphCount; ++idx) {
        QVector<double> values;
        values.reserve(count);
        const double freq = 0.0015 * (1 + idx * 0.3);
        const double phase = idx * pi / 6.0;
        for (int i = 0; i < count; ++i) {
            double x = keys[i];
            double v = std::sin(freq * x + phase);
            v += (QRandomGenerator::global()->bounded(200) - 100) / 100000.0;
            values.push_back(v);
        }
        emit handle_sendDataReady(idx, keys, values, m_lastKey);    // 发送数据就绪信号
    }
}

/*----------
    主窗口类
-------------*/
qCustomPlotDemo::qCustomPlotDemo(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::qCustomPlotDemoClass())
{
    ui->setupUi(this);

    init_mainWidget();
    init_workerModule();
    init_Connect();
}

qCustomPlotDemo::~qCustomPlotDemo()
{
    if (m_workerThread) {
        QMetaObject::invokeMethod(m_worker, "stop", Qt::QueuedConnection);
        m_workerThread->quit();
        m_workerThread->wait();
        m_worker->deleteLater();
        m_workerThread->deleteLater();
    }
    delete ui;
}

////---------------------------------------------------------------------------------------------------------------------------------------
////-----------------------------------------------------------------初始化(init)模块------------------------------------------------------
////---------------------------------------------------------------------------------------------------------------------------------------
/*  初始化信号槽
*/
void qCustomPlotDemo::init_Connect() {
    //信号：开始按钮被点击    槽：开始生成数据
    connect(m_startBtn, &QPushButton::clicked, this, &qCustomPlotDemo::handle_startGeneration);
    //信号：暂停按钮被点击    槽：暂停生成数据
    connect(m_pauseBtn, &QPushButton::clicked, this, &qCustomPlotDemo::handle_pauseGeneration);
    //信号：数据就绪    
    connect(m_worker, &DataWorker::handle_sendDataReady, this, &qCustomPlotDemo::handle_showData, Qt::QueuedConnection);

    // 事件循环起始时再次启用OpenGL与设备像素比，确保上下文有效
    QTimer::singleShot(0, this, [this]() {
        for (auto* p : m_plots) {
            p->setOpenGl(true, 8);
            p->replot(QCustomPlot::rpImmediateRefresh);
        }
    });
}

/*  初始化主界面
*/
void qCustomPlotDemo::init_mainWidget() {

    // 初始化布局和控件
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    m_startBtn = new QPushButton(QStringLiteral("开始"), this);
    m_pauseBtn = new QPushButton(QStringLiteral("暂停"), this);
    buttonLayout->addWidget(m_startBtn);
    buttonLayout->addWidget(m_pauseBtn);
    rootLayout->addLayout(buttonLayout);
    QGridLayout* grid = new QGridLayout();
    rootLayout->addLayout(grid, 1);

    // 中文名 + 颜色
    const QList<QPair<QString, QColor>> series = {
        {QStringLiteral("红"), QColor(Qt::red)},
        {QStringLiteral("蓝"), QColor(Qt::blue)},
        {QStringLiteral("紫"), QColor(128, 0, 128)},
        {QStringLiteral("绿"), QColor(Qt::green)},
        {QStringLiteral("黄"), QColor(Qt::yellow)},
        {QStringLiteral("粉"), QColor(255, 182, 193)}
    };

    // 初始化绘图控件
    for (int i = 0; i < series.size(); ++i){
        QCustomPlot* p = new QCustomPlot(this);   // 单个绘图控件
        p->setOpenGl(true, 8);
        p->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
        p->legend->setVisible(true);              // 显示图例
        p->xAxis->setLabel("样本索引");           // X 轴标签
        p->setPlottingHint(QCP::phCacheLabels, true);
        p->xAxis->setRange(0, 1);                  // 初次绘制范围
        p->replot(QCustomPlot::rpImmediateRefresh);// 立即重绘以避免空白
        p->yAxis->setRange(-2.0, 2.0);

        QCPGraph* g = p->addGraph();              // 添加折线图
        QPen pen(series[i].second);
        pen.setWidth(2);
        g->setPen(pen);
        g->setName(series[i].first);
        g->setAdaptiveSampling(true);

        m_plots.push_back(p);
        m_graphs.push_back(g);

        int row = i / 2;
        int col = i % 2;
        grid->addWidget(p, row, col);
    }
}

/*  初始化数据生成模块
*/
void qCustomPlotDemo::init_workerModule()
{
    m_workerThread = new QThread(this);
    m_worker = new DataWorker(m_graphs.size());
    m_worker->moveToThread(m_workerThread);
    qRegisterMetaType<QVector<double>>("QVector<double>");
    m_workerThread->start();
}

/*  开始生成数据
*/
void qCustomPlotDemo::handle_startGeneration()
{
    if (!m_running){
        m_running = true;
        QMetaObject::invokeMethod(m_worker, "handle_Start", Qt::QueuedConnection);
    }
}

/*  暂停生成数据
*/
void qCustomPlotDemo::handle_pauseGeneration()
{
    m_running = false;
    QMetaObject::invokeMethod(m_worker, "handle_Stop", Qt::QueuedConnection);
}

/*  显示数据
*   idx:X轴索引    keys:    values:    lastKey:
*/
void qCustomPlotDemo::handle_showData(int idx, const QVector<double>& keys, const QVector<double>& values, int lastKey)
{
    m_key = lastKey;
    if (m_key <= m_capPoints) {
        m_graphs[idx]->addData(keys, values);
    } else {
        m_graphs[idx]->data()->removeBefore(m_key - m_capPoints + 1);
        m_graphs[idx]->addData(keys, values);
    }
    double startKey = m_key > m_capPoints ? (m_key - m_capPoints + 1) : 0;
    m_plots[idx]->xAxis->setRange(startKey, m_key);
    m_plots[idx]->replot(QCustomPlot::rpQueuedReplot);
}