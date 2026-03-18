#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , game(new GameLogic(this))
{
    ui->setupUi(this);

    ui->logTextEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->recordsTextEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    connect(game, &GameLogic::logMessage, this, &MainWindow::addToLog);

    connect(ui->newGameButton, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(ui->checkButton, &QPushButton::clicked, this, &MainWindow::onCheck);
    connect(ui->gameMenuButton, &QPushButton::clicked, this, &MainWindow::onGameMenu);
    connect(ui->recordsMenuButton, &QPushButton::clicked, this, &MainWindow::onRecordsMenu);

    ui->stackedWidget->setCurrentIndex(0);
    ui->inputLineEdit->setEnabled(false);
    ui->checkButton->setEnabled(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onNewGame()
{
    if (isPlaying) {
        game->saveScore();
        addToLog("[game]: Вы заработали " + QString::number(game->getScore()) + " баллов.");
    }

    game->startNewGame();
    isPlaying = true;
    ui->inputLineEdit->setEnabled(true);
    ui->checkButton->setEnabled(true);
    ui->logTextEdit->clear();
}

void MainWindow::onCheck()
{
    if (!isPlaying) return;

    QString answer = game->processGuess(ui->inputLineEdit->text());
    ui->inputLineEdit->clear();
    addToLog(answer);

    if (answer.contains("отгадали слово")) {
        if (QMessageBox::question(this, "Продолжить?", "Желаете продолжить?",
                                  QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
            game->startNewGame();
        } else {
            game->saveScore();
            addToLog("[game]: Игра окончена. Всего: " + QString::number(game->getScore()) + " баллов");
            isPlaying = false;
            ui->inputLineEdit->setEnabled(false);
            ui->checkButton->setEnabled(false);
        }
    }
    else if (answer.contains("Попытки закончились")) {
        game->saveScore();
        isPlaying = false;
        ui->inputLineEdit->setEnabled(false);
        ui->checkButton->setEnabled(false);
    }
}

void MainWindow::onGameMenu()
{
    ui->stackedWidget->setCurrentIndex(0);
}

void MainWindow::onRecordsMenu()
{
    ui->stackedWidget->setCurrentIndex(1);
    updateRecords();
}

void MainWindow::addToLog(const QString &text)
{
    ui->logTextEdit->append(text);
}

void MainWindow::updateRecords()
{
    QString path = QDir::currentPath() + "/records.txt";
    QFile file(path);
    QStringList scores;

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (!line.isEmpty()) scores.append(line);
        }
    }

    std::sort(scores.begin(), scores.end(), [](const QString &a, const QString &b){
        return a.toInt() > b.toInt();
    });

    QString text = "ТОП РЕКОРДОВ:\n\n";
    for (int i = 0; i < qMin(10, scores.size()); ++i) {
        text += QString("%1 место: %2 баллов\n").arg(i+1).arg(scores[i]);
    }
    if (scores.isEmpty()) text += "Пока нет рекордов";

    ui->recordsTextEdit->setPlainText(text);
}
