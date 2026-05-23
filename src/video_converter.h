#ifndef VIDEO_CONVERTER_H
#define VIDEO_CONVERTER_H

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QProcess>
#include <QFileInfo>
#include <QThread>

class VideoConverterApp : public QMainWindow
{
    Q_OBJECT

public:
    VideoConverterApp(QWidget *parent = nullptr);
    ~VideoConverterApp();

private slots:
    void selectFile();
    void convertVideo();
    void onProcessReadyReadStandardOutput();
    void onProcessReadyReadStandardError();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    void setupUI();
    void updateFileText(const QString &text);
    void updateStatus(const QString &message);
    void setButtonsState(bool enabled);

    QLabel *fileLabel;
    QTextEdit *fileText;
    QPushButton *selectButton;
    QPushButton *convertButton;
    QLabel *statusLabel;
    QTextEdit *statusText;

    QString selectedFile;
    QProcess *ffmpegProcess;
    QString outputPath;
};

#endif
