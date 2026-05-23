#include "video_converter.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>

VideoConverterApp::VideoConverterApp(QWidget *parent)
    : QMainWindow(parent)
    , ffmpegProcess(new QProcess(this))
{
    setWindowTitle("M4S转MP4转换器");
    setMinimumSize(600, 450);
    resize(600, 450);

    setupUI();

    connect(ffmpegProcess, &QProcess::readyReadStandardOutput, this, &VideoConverterApp::onProcessReadyReadStandardOutput);
    connect(ffmpegProcess, &QProcess::readyReadStandardError, this, &VideoConverterApp::onProcessReadyReadStandardError);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(ffmpegProcess, &QProcess::finished, this, &VideoConverterApp::onProcessFinished);
#else
    connect(ffmpegProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, &VideoConverterApp::onProcessFinished);
#endif
}

VideoConverterApp::~VideoConverterApp()
{
    if (ffmpegProcess->state() == QProcess::Running) {
        ffmpegProcess->kill();
        ffmpegProcess->waitForFinished();
    }
}

void VideoConverterApp::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    fileLabel = new QLabel("文件路径：", this);
    mainLayout->addWidget(fileLabel);

    fileText = new QTextEdit(this);
    fileText->setMaximumHeight(80);
    fileText->setReadOnly(true);
    mainLayout->addWidget(fileText);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    selectButton = new QPushButton("选择文件", this);
    convertButton = new QPushButton("转换", this);
    convertButton->setEnabled(false);

    buttonLayout->addWidget(selectButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(convertButton);
    mainLayout->addLayout(buttonLayout);

    statusLabel = new QLabel("状态：请选择文件", this);
    mainLayout->addWidget(statusLabel);

    statusText = new QTextEdit(this);
    statusText->setReadOnly(true);
    mainLayout->addWidget(statusText);

    connect(selectButton, &QPushButton::clicked, this, &VideoConverterApp::selectFile);
    connect(convertButton, &QPushButton::clicked, this, &VideoConverterApp::convertVideo);
}

void VideoConverterApp::selectFile()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择M4S文件",
        QString(),
        "M4S文件 (*.m4s);;所有文件 (*.*)"
    );

    if (!filePath.isEmpty()) {
        selectedFile = filePath;
        updateFileText(filePath);
        updateStatus("已选择文件：" + filePath);
        convertButton->setEnabled(true);
    }
}

void VideoConverterApp::updateFileText(const QString &text)
{
    fileText->clear();
    fileText->append(text);
}

void VideoConverterApp::updateStatus(const QString &message)
{
    statusText->append(message);
    QTextCursor cursor = statusText->textCursor();
    cursor.movePosition(QTextCursor::End);
    statusText->setTextCursor(cursor);
    statusLabel->setText("状态：" + message);
}

void VideoConverterApp::setButtonsState(bool enabled)
{
    selectButton->setEnabled(enabled);
    convertButton->setEnabled(enabled && !selectedFile.isEmpty());
}

void VideoConverterApp::convertVideo()
{
    if (selectedFile.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先选择文件！");
        return;
    }

    QFileInfo inputInfo(selectedFile);
    if (!inputInfo.exists()) {
        QMessageBox::critical(this, "文件错误", "文件不存在：" + selectedFile);
        return;
    }

    QFileInfo fileInfo(selectedFile);
    QString inputDir = fileInfo.absolutePath();
    QString outputFilename = fileInfo.completeBaseName() + ".mp4";
    outputPath = QDir(inputDir).filePath(outputFilename);

    updateStatus("开始转换...");
    updateStatus("输出文件：" + outputPath);

    setButtonsState(false);

    QStringList arguments;
    arguments << "-i" << selectedFile << "-c" << "copy" << "-y" << outputPath;

    updateStatus("正在执行FFmpeg转换...");
    ffmpegProcess->start("ffmpeg", arguments);
}

void VideoConverterApp::onProcessReadyReadStandardOutput()
{
    QByteArray output = ffmpegProcess->readAllStandardOutput();
    QString outputStr = QString::fromLocal8Bit(output);
    QStringList lines = outputStr.split("\n", Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        updateStatus(line.trimmed());
    }
}

void VideoConverterApp::onProcessReadyReadStandardError()
{
    QByteArray output = ffmpegProcess->readAllStandardError();
    QString outputStr = QString::fromLocal8Bit(output);
    QStringList lines = outputStr.split("\n", Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        updateStatus(line.trimmed());
    }
}

void VideoConverterApp::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    setButtonsState(true);

    if (exitCode == 0 && exitStatus == QProcess::NormalExit) {
        updateStatus("转换成功！");
        QMessageBox::information(this, "成功", "视频转换成功！\n输出文件：" + outputPath);
    } else {
        QString errorMsg = "FFmpeg执行失败，返回码：" + QString::number(exitCode);
        updateStatus(errorMsg);
        QMessageBox::critical(this, "转换错误", errorMsg);
    }

    updateStatus("转换结束");
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    VideoConverterApp window;
    window.show();
    return app.exec();
}
